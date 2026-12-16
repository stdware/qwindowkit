# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Builds or installs the CMake tree of the Meson project.
#
# cmake -DTREE=<build_dir> [-DSTAMP=<output>] -P cmake/MesonBuild.cmake
#
# STAMP names the output of the Meson custom target. Without STAMP, the installation prefix
# includes Meson's staging directory, which must be applied exactly once.
#]]
cmake_minimum_required(VERSION 3.21)

if(DEFINED STAMP)
    execute_process(COMMAND "${CMAKE_COMMAND}" --build "${TREE}" COMMAND_ERROR_IS_FATAL ANY)
    file(TOUCH "${STAMP}")
elseif(DEFINED ENV{MESON_INSTALL_DESTDIR_PREFIX})
    unset(ENV{DESTDIR})
    execute_process(
        COMMAND "${CMAKE_COMMAND}" --install "${TREE}" --prefix "$ENV{MESON_INSTALL_DESTDIR_PREFIX}"
        COMMAND_ERROR_IS_FATAL ANY
    )
else()
    message(FATAL_ERROR "A Meson build output or installation prefix is required.")
endif()
