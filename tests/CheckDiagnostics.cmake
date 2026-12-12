# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.21)

# Exercise the consumer entry point in a separate process because rejection is fatal.
if(DEFINED SAMPLE)
    include("${CMAKE_CURRENT_LIST_DIR}/buildsystems/testing/ConsumerBuildCommon.cmake")
    qwk_check_no_warnings("diagnostic sample" "${SAMPLE}")
    return()
endif()

function(check_sample _expected _sample)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DSAMPLE=${_sample}" -P "${CMAKE_CURRENT_LIST_FILE}"
        RESULT_VARIABLE _code ERROR_VARIABLE _error TIMEOUT 5)
    if(_expected STREQUAL "reject")
        if(NOT "${_code}" STREQUAL "1" OR NOT _error MATCHES "diagnostic sample reported")
            message(FATAL_ERROR "Expected diagnostic rejection for '${_sample}', got ${_code}: ${_error}")
        endif()
    elseif(NOT "${_code}" STREQUAL "0")
        message(FATAL_ERROR "Unexpected rejection for '${_sample}': ${_error}")
    endif()
endfunction()

check_sample(accept "  0 Warning(s)\r\n\t0 Warning(s)\nWarnings enabled\nnotQWARN\n")
check_sample(reject "QWARN  : Fixture::case() diagnostic")
check_sample(reject "prefix 0 Warning(s)")
check_sample(reject " 0 Warning(s)\r\nsource.cpp: WaRnInG C1234\n")
check_sample(reject "text;[input]\nqwarn\n0 Warning(s)")
