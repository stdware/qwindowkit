# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Runs a Qt Test executable and checks its result. qwk_add_qt_test() in tests/TestTargets.cmake
# registers the tests that use the script.
#
# cmake -DTEST_EXE=<exe> -DRESULT_FILE=<path> -DPROCESS_TIMEOUT=<seconds>
#       -DQWK_BIN_DIR=<dir> -DQT_BIN_DIR=<dir>
#       [-DTEST_FUNCTIONS=<function>,...] [-DEXPECTED_PASSES=<count>] [-DDESKTOP_TIMEOUT=<seconds>]
#       -P RunQtTest.cmake
#
# On Windows, QWK_BIN_DIR and QT_BIN_DIR precede PATH. The executable runs the comma-separated
# TEST_FUNCTIONS, or all functions if TEST_FUNCTIONS is empty, and writes its reports to
# <RESULT_FILE>.txt and <RESULT_FILE>.xml. The script prints the text report and fails if the
# executable fails or runs longer than PROCESS_TIMEOUT. If EXPECTED_PASSES is set, the script also
# fails if the number of passes differs, including initialization and cleanup, or if the report
# contains a skip or an expected failure, therefore a lost test function or data row fails.
#]]
include("${CMAKE_CURRENT_LIST_DIR}/Diagnostics.cmake")
if(WIN32)
    set(ENV{PATH} "${QWK_BIN_DIR};${QT_BIN_DIR};$ENV{PATH}")
    if(DEFINED DESKTOP_TIMEOUT)
        # RESOURCE_LOCK applies within a single CTest run. A window from another build tree
        # previously interrupted the native menu loop before WM_ENTERIDLE.
        file(TO_CMAKE_PATH "$ENV{TEMP}" _temp)
        if(NOT IS_DIRECTORY "${_temp}")
            message(FATAL_ERROR "A Windows desktop test requires a valid TEMP directory.")
        endif()
        file(LOCK "${_temp}/qwindowkit-desktop.lock" GUARD PROCESS TIMEOUT ${DESKTOP_TIMEOUT})
    endif()
endif()

string(REPLACE "," ";" _functions "${TEST_FUNCTIONS}")
file(REMOVE "${RESULT_FILE}.txt" "${RESULT_FILE}.xml")
execute_process(COMMAND "${TEST_EXE}" ${_functions}
    -o "${RESULT_FILE}.txt,txt" -o "${RESULT_FILE}.xml,xml"
    OUTPUT_VARIABLE _output ERROR_VARIABLE _output
    RESULT_VARIABLE _result TIMEOUT ${PROCESS_TIMEOUT})
if(_output)
    message("${_output}")
endif()
if(EXISTS "${RESULT_FILE}.txt")
    file(READ "${RESULT_FILE}.txt" _report)
    message("${_report}")
endif()
if(NOT "${_result}" STREQUAL "0")
    message(FATAL_ERROR
        "${TEST_EXE} failed or exceeded the ${PROCESS_TIMEOUT}-second limit: ${_result}")
endif()

qwk_check_no_warnings("${TEST_EXE}" "${_output}\n${_report}")

if(DEFINED EXPECTED_PASSES)
    file(READ "${RESULT_FILE}.xml" _xml)
    string(REGEX MATCHALL "<Incident type=\"pass\"" _passes "${_xml}")
    list(LENGTH _passes _pass_count)
    if(NOT _pass_count EQUAL EXPECTED_PASSES OR _xml MATCHES "<Incident type=\"(skip|xfail)\"")
        message(FATAL_ERROR "Expected ${EXPECTED_PASSES} passes without skips or expected "
            "failures; got ${_pass_count}")
    endif()
endif()
