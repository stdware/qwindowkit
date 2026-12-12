# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.21)
include("${CMAKE_CURRENT_LIST_DIR}/../testing/ConsumerBuildCommon.cmake")
qwk_require_variables(INSTALL_PREFIX QT_PREFIX USE_WIDGETS USE_QUICK CASE)
qwk_reset_consumer_directory()
qwk_consumer_configure_command(_configure "${INSTALL_PREFIX}"
    "-DQT_PREFIX=${QT_PREFIX}" "-DUSE_WIDGETS=${USE_WIDGETS}" "-DUSE_QUICK=${USE_QUICK}"
    "-DCASE=${CASE}")
execute_process(COMMAND ${_configure}
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error TIMEOUT 120)
if(CASE MATCHES "^(missing-required|unknown-required)$")
    if(NOT "${result}" MATCHES "^[1-9][0-9]*$" OR
       NOT "${output}${error}" MATCHES "Unavailable QWindowKit components:")
        message(FATAL_ERROR "Expected package-level component failure, got ${result}\n${output}\n${error}")
    endif()
    message(STATUS "${CASE}: rejected during package discovery with a component diagnostic")
    return()
endif()
if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "${CASE}: configuration failed (${result})\n${output}\n${error}")
endif()
qwk_check_no_warnings("${CASE}: configuration" "${output}\n${error}")
if(NOT CASE STREQUAL "quiet-missing")
    qwk_build_consumer(240)
    message(STATUS "${CASE}: component states, exports and consumer link passed")
endif()
