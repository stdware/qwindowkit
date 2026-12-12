# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Computes the install prefix and initialization directory relative to an integration file.
#
# qwk_get_integration_paths(<prefix_var> <init_var> <install_dir>)
#
# <install_dir> and QWINDOWKIT_INSTALL_INIT_DIR are relative to CMAKE_INSTALL_PREFIX.
# Both results use forward slashes without a trailing slash. The caller supplies the syntax of
# the consuming build system.
#]]
function(qwk_get_integration_paths _prefix_var _init_var _install_dir)
    set(_base "${CMAKE_INSTALL_PREFIX}/${_install_dir}")
    file(RELATIVE_PATH _prefix "${_base}" "${CMAKE_INSTALL_PREFIX}")
    file(RELATIVE_PATH _init "${_base}" "${CMAKE_INSTALL_PREFIX}/${QWINDOWKIT_INSTALL_INIT_DIR}")
    string(REGEX REPLACE "/$" "" _prefix "${_prefix}")
    string(REGEX REPLACE "/$" "" _init "${_init}")
    set(${_prefix_var} "${_prefix}" PARENT_SCOPE)
    set(${_init_var} "${_init}" PARENT_SCOPE)
endfunction()
