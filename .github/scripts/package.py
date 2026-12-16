# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

"""Packages the installations of all configurations of a CI job into one archive.

Usage: package.py --stage <dir> --format <elf|macho|pe-msvc|pe-clang-cl|pe-mingw> --output <file>

<stage> contains one installation per configuration, in a directory named after the
configuration. The configurations Debug and RelWithDebInfo carry debug information, which the
package contains in separate files next to each binary.

- elf: <binary>.debug, linked from the binary with a .gnu_debuglink section.
- macho: <binary>.dSYM, created by dsymutil. The debug map is removed from the binary afterwards,
  and the binary is signed again ad hoc, because the change invalidates its signature.
- pe-msvc: <binary>.pdb, installed with each DLL. A static library of a static build
  requires the compiler program database next to the library. A library
  next to a DLL of the same name is an import library and carries no debug information. The
  object files of an object library, which a static build installs in objects-<config>/<target>,
  receive the compiler program database <target>.pdb in their directory, where the linker of a
  consumer looks for it.
- pe-clang-cl: linker program databases as for pe-msvc. Static libraries and object files
  contain CodeView symbols and types instead of references to compiler program databases.
- pe-mingw: <binary>.debug, as for elf.

Static libraries and object files on ELF and Mach-O platforms keep their debug information,
because the linker of a consumer copies it into the linked binary.

The script then checks every configuration: a binary contains no debug information, a binary of a
configuration with debug information has its separate file, and on ELF and Mach-O a binary of
Release and MinSizeRel is stripped. A failed check is an error. Finally the stage directory is
archived as a gzip-compressed tar file, which keeps symbolic links and file modes.

The tools are taken from the environment variables OBJCOPY, OBJDUMP and READELF, which default to
objcopy, objdump and readelf, and dsymutil, strip, nm and codesign are taken from PATH. objdump
lists the sections of ELF and PE files, and readelf also lists the symbol table of an ELF file,
which objdump omits.
"""

import argparse
import os
import subprocess
import sys
import tarfile
from pathlib import Path

DEBUG_CONFIGS = {"Debug", "RelWithDebInfo"}
STRIPPED_CONFIGS = {"Release", "MinSizeRel"}


def run(*command: str) -> str:
    result = subprocess.run(command, capture_output=True, text=True, errors="replace")
    if result.returncode != 0:
        raise SystemExit(f"command failed ({result.returncode}): {' '.join(command)}\n"
                         f"{result.stdout}{result.stderr}")
    return result.stdout


ELF_RELOCATABLE = 1
MACHO_OBJECT = 1


def is_binary(path: Path, binary_format: str) -> bool:
    """Returns whether a regular file is an executable, a shared library or a module.

    Relocatable object files are inputs of a linker and are not binaries in this sense.
    """
    if path.is_symlink() or not path.is_file():
        return False
    with path.open("rb") as file:
        header = file.read(18)
    if binary_format == "elf":
        if header[:4] != b"\x7fELF" or len(header) < 18:
            return False
        byteorder = "little" if header[5] == 1 else "big"
        return int.from_bytes(header[16:18], byteorder) != ELF_RELOCATABLE
    if binary_format == "macho":
        if header[:4] == b"\xca\xfe\xba\xbe":
            return True
        if header[:4] not in (b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe") or len(header) < 16:
            return False
        return int.from_bytes(header[12:16], "little") != MACHO_OBJECT
    return header[:2] == b"MZ" and path.suffix.lower() in (".dll", ".exe")


def section_names(path: Path) -> list[str]:
    """Returns the names of the sections of an ELF or PE file that objdump lists."""
    output = run(os.environ.get("OBJDUMP", "objdump"), "-h", str(path))
    names = []
    for line in output.splitlines():
        fields = line.split()
        if len(fields) > 1 and fields[0].isdigit():
            names.append(fields[1])
    return names


def has_symbol_table(path: Path) -> bool:
    """Returns whether an ELF file contains the section .symtab."""
    output = run(os.environ.get("READELF", "readelf"), "--sections", "--wide", str(path))
    return any(" .symtab " in line for line in output.splitlines())


def has_dwarf(path: Path) -> bool:
    return any(name.startswith((".debug_", ".zdebug_")) for name in section_names(path))


def split_dwarf(path: Path) -> Path:
    objcopy = os.environ.get("OBJCOPY", "objcopy")
    debug = path.with_name(path.name + ".debug")
    run(objcopy, "--only-keep-debug", str(path), str(debug))
    run(objcopy, "--strip-debug", f"--add-gnu-debuglink={debug}", str(path))
    return debug


def split_macho(path: Path) -> Path:
    bundle = path.with_name(path.name + ".dSYM")
    run("dsymutil", str(path), "-o", str(bundle))
    run("strip", "-S", str(path))
    run("codesign", "--force", "--sign", "-", str(path))
    return bundle


def has_stabs(path: Path) -> bool:
    """Returns whether a Mach-O file contains a debug map, which nm prints with the type '-'."""
    return any(len(line.split()) > 2 and line.split()[1] == "-"
               for line in run("nm", "-a", str(path)).splitlines())


def has_local_symbols(path: Path) -> bool:
    return "non-external" in run("nm", "-m", str(path))


def static_libraries(directory: Path) -> list[Path]:
    """Returns the static libraries of an MSVC installation, which have no DLL of the same name."""
    dlls = {p.stem.lower() for p in directory.rglob("*.dll")}
    return [p for p in sorted(directory.rglob("*.lib"))
            if p.is_file() and p.stem.lower() not in dlls]


def object_library(path: Path, directory: Path, config: str) -> str:
    """Returns the name of the object library whose installed object file is path."""
    parts = path.relative_to(directory).parts
    marker = f"objects-{config}"
    if marker not in parts or parts.index(marker) + 2 >= len(parts):
        raise SystemExit(f"{path} is not in {marker}/<target>")
    return parts[parts.index(marker) + 1]


def has_dsym_data(bundle: Path) -> bool:
    dwarf = bundle / "Contents" / "Resources" / "DWARF"
    return dwarf.is_dir() and any(dwarf.iterdir())


def check_symbols(binary: Path, config: str, binary_format: str) -> None:
    if binary_format == "macho":
        split, has_data, embedded = split_macho, has_dsym_data, has_stabs
        unstripped = has_local_symbols
    else:
        split, has_data, embedded = split_dwarf, has_dwarf, has_dwarf
        unstripped = has_symbol_table if binary_format == "elf" else None

    if config in DEBUG_CONFIGS:
        debug = split(binary)
        if not has_data(debug):
            raise SystemExit(f"{debug} contains no debug information")
    if embedded(binary):
        raise SystemExit(f"{binary} contains debug information")
    if config in STRIPPED_CONFIGS and unstripped and unstripped(binary):
        raise SystemExit(f"{binary} is not stripped")


def package_config(directory: Path, config: str, binary_format: str) -> None:
    binaries = [p for p in sorted(directory.rglob("*")) if is_binary(p, binary_format)]
    if binary_format == "pe-msvc":
        binaries += static_libraries(directory)
    elif binary_format == "pe-clang-cl":
        # clang-cl embeds debug information even with /Zi. A static build can contain only
        # archives and objects. Requiring a compiler PDB previously rejected such packages.
        archives = static_libraries(directory)
        if config in DEBUG_CONFIGS:
            for path in archives + sorted(directory.rglob("*.obj")):
                if not {".debug$S", ".debug$T"}.issubset(section_names(path)):
                    raise SystemExit(f"{path} contains no embedded CodeView symbols or types")
        if archives and not binaries:
            return
    if not binaries:
        raise SystemExit(f"no binaries in {directory}")
    for binary in binaries:
        if binary_format in ("elf", "pe-mingw", "macho"):
            check_symbols(binary, config, binary_format)
        elif config in DEBUG_CONFIGS and not binary.with_suffix(".pdb").is_file():
            raise SystemExit(f"missing program database for {binary}")
        print(f"{config}: {binary.relative_to(directory)}")
    if binary_format == "pe-msvc" and config in DEBUG_CONFIGS:
        for obj in directory.rglob("*.obj"):
            name = object_library(obj, directory, config)
            if not obj.with_name(name + ".pdb").is_file():
                raise SystemExit(f"missing compiler program database for {obj}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--stage", type=Path, required=True)
    parser.add_argument("--format", choices=("elf", "macho", "pe-msvc", "pe-clang-cl", "pe-mingw"),
                        required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    configs = sorted(p.name for p in args.stage.iterdir() if p.is_dir())
    if not configs:
        raise SystemExit(f"no configurations in {args.stage}")
    for config in configs:
        package_config(args.stage / config, config, args.format)

    root = args.output.name.removesuffix(".tar.gz")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tarfile.open(args.output, "w:gz") as archive:
        for config in configs:
            archive.add(args.stage / config, arcname=f"{root}/{config}")
    print(f"packaged {', '.join(configs)} into {args.output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
