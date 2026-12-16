# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Reads the generated CTest manifest once per inspection, including all enabled subdirectories.
if(NOT DEFINED BUILD_DIR OR "${BUILD_DIR}" STREQUAL "")
    message(FATAL_ERROR "BUILD_DIR is required")
endif()
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${BUILD_DIR}"
    -C "${BUILD_CONFIG}" --show-only=json-v1
    RESULT_VARIABLE result OUTPUT_VARIABLE manifest ERROR_VARIABLE error TIMEOUT 30)
if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "Could not inspect CTest registrations (${result}): ${error}")
endif()
string(JSON count LENGTH "${manifest}" tests)
if(count EQUAL 0)
    message(FATAL_ERROR "No tests registered")
endif()
math(EXPR last "${count} - 1")
set(test_names)
foreach(index RANGE 0 ${last})
    string(JSON name GET "${manifest}" tests ${index} name)
    list(APPEND test_names "${name}")
endforeach()
