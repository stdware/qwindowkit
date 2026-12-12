# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# qwk_add_test_executable(<target> [additional sources...])
#
# Builds a Qt Test executable from <target>.cpp or <target>.mm and optional fixture sources.
# Module-specific dependencies and test registration belong to the suite directory.
#]]
function(qwk_add_test_executable _target)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_target}.mm")
        set(_source "${_target}.mm")
    else()
        set(_source "${_target}.cpp")
    endif()
    add_executable(${_target} "${_source}" ${ARGN})
    set_target_properties(${_target} PROPERTIES AUTOMOC ON)
    target_compile_features(${_target} PRIVATE cxx_std_20)
    target_link_libraries(${_target} PRIVATE Qt6::Test)
endfunction()

# Links the selected UI modules and enables the corresponding test sections.
function(qwk_test_ui_modules _target)
    foreach(_module IN LISTS ARGN)
        if(_module IN_LIST QWK_ENABLED_MODULES)
            string(TOUPPER "${_module}" _key)
            target_link_libraries(${_target} PRIVATE QWK${_module})
            target_compile_definitions(${_target} PRIVATE TEST_${_key})
        endif()
    endforeach()
endfunction()

#[[
# Registers a Qt Test executable as a test that runs through RunQtTest.cmake.
#
# qwk_add_qt_test(<name> <target>
#     TIMEOUT <seconds>
#     [PASSES <count>]
#     [FUNCTIONS <function>...]
#     [ENVIRONMENT <name>=<value>...]
#     [LABELS <label>...]
#     [RESOURCE_LOCK <resource>]
# )
#
# TIMEOUT includes 5 seconds for reporting after the process deadline. On Windows the CTest
# timeout also includes the wait for the desktop lock across build trees. PASSES requires
# the exact number of passes and rejects skips and expected failures. FUNCTIONS selects test
# functions, and ENVIRONMENT sets variables for the executable. The reports are written to
# <name>-<config>.txt and <name>-<config>.xml in the current binary directory.
#]]
function(qwk_add_qt_test _name _target)
    set(options)
    set(oneValueArgs TIMEOUT PASSES RESOURCE_LOCK)
    set(multiValueArgs FUNCTIONS ENVIRONMENT LABELS)
    cmake_parse_arguments(FUNC "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(FUNC_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "qwk_add_qt_test: unknown arguments: ${FUNC_UNPARSED_ARGUMENTS}")
    endif()

    if(NOT FUNC_TIMEOUT GREATER 5)
        message(FATAL_ERROR "qwk_add_qt_test: TIMEOUT must be greater than 5 seconds")
    endif()

    math(EXPR _process_timeout "${FUNC_TIMEOUT} - 5")
    set(_arguments
        "-DTEST_EXE=$<TARGET_FILE:${_target}>"
        "-DRESULT_FILE=${CMAKE_CURRENT_BINARY_DIR}/${_name}-$<CONFIG>"
        "-DPROCESS_TIMEOUT=${_process_timeout}"
        "-DQWK_BIN_DIR=$<TARGET_FILE_DIR:QWKCore>"
        "-DQT_BIN_DIR=$<TARGET_FILE_DIR:Qt6::Core>"
    )

    if(DEFINED FUNC_PASSES)
        list(APPEND _arguments "-DEXPECTED_PASSES=${FUNC_PASSES}")
    endif()

    if(FUNC_FUNCTIONS)
        list(JOIN FUNC_FUNCTIONS "," _functions)
        list(APPEND _arguments "-DTEST_FUNCTIONS=${_functions}")
    endif()

    if(WIN32 AND FUNC_RESOURCE_LOCK STREQUAL "desktop")
        set(_desktop_timeout 120)
        list(APPEND _arguments "-DDESKTOP_TIMEOUT=${_desktop_timeout}")
        math(EXPR FUNC_TIMEOUT "${FUNC_TIMEOUT} + ${_desktop_timeout}")
    endif()

    add_test(NAME ${_name}
        COMMAND ${CMAKE_COMMAND} -E env ${FUNC_ENVIRONMENT}
            ${CMAKE_COMMAND} ${_arguments} -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/RunQtTest.cmake")
    set_tests_properties(${_name} PROPERTIES TIMEOUT ${FUNC_TIMEOUT})

    if(FUNC_LABELS)
        set_tests_properties(${_name} PROPERTIES LABELS "${FUNC_LABELS}")
    endif()

    if(FUNC_RESOURCE_LOCK)
        set_tests_properties(${_name} PROPERTIES RESOURCE_LOCK ${FUNC_RESOURCE_LOCK})
    endif()
endfunction()
