# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

"""Runs a command of the CI and fails if the command fails or its output contains a warning.

Usage: run_strict.py <command> [<argument>...]

The output of the command, standard output and standard error merged, is printed while the command
runs. A line is a warning if it contains the word "warning" in any letter case or the tag QWARN of
Qt Test. The summary line "N Warning(s)" of MSBuild is not a warning, because MSBuild reports every
warning on a line of its own as well. Every warning is reported as an annotation of GitHub Actions,
and the exit code is 1 if a warning occurred and the exit code of the command otherwise.
"""

import json
from pathlib import Path
import re
import subprocess
import sys

RULES = json.loads((Path(__file__).resolve().parents[2] / "tests/diagnostics.json").read_text(
    encoding="utf-8"))
WARNING = re.compile(RULES["pattern"])
SUMMARY = re.compile(RULES["summary"])


def is_warning(line: str) -> bool:
    normalized = line.lower()
    return bool(WARNING.search(normalized) and not SUMMARY.fullmatch(normalized))


def main() -> int:
    command = sys.argv[1:]
    if not command:
        print("usage: run_strict.py <command> [<argument>...]", file=sys.stderr)
        return 2

    print("+ " + subprocess.list2cmdline(command), flush=True)
    process = subprocess.Popen(
        command,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        errors="replace",
        bufsize=1,
    )
    warnings = []
    assert process.stdout is not None
    for line in process.stdout:
        sys.stdout.write(line)
        stripped = line.rstrip("\r\n")
        if is_warning(stripped):
            warnings.append(stripped)
    code = process.wait()
    sys.stdout.flush()

    for warning in warnings:
        print(f"::error title=Warning::{warning}", flush=True)
    if code != 0:
        print(f"::error title=Command failed::exit code {code}", flush=True)
        return code
    if warnings:
        print(f"::error title=Warnings::{len(warnings)} warning lines", flush=True)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
