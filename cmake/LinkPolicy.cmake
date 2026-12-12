# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# With the OLD behavior of CMP0156, which a minimum version below 3.29 selects, CMake repeats a
# static library on the link line of each target that also depends on it through another static
# library, and the Apple linker warns about the repetition. The NEW behavior removes the repetition
# for the Apple and Windows linkers. The minimum version is not raised to 3.29 for this purpose,
# because the version range would also enable the scanning for C++20 modules of CMP0155.
if(POLICY CMP0156)
    cmake_policy(SET CMP0156 NEW)
    # Qt 6.9 otherwise resets CMP0156 to OLD in qt6_add_executable() and qt6_add_plugin().
    # CMake 4.5 reports a deprecation warning for each such target.
    set(QT_FORCE_CMP0156_TO_NEW ON)
endif()
