# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Standalone consumer builds run under cmake -P without the main project scope.
include("${CMAKE_CURRENT_LIST_DIR}/../../Diagnostics.cmake")

#[[
    Abort unless every named variable arrived with a value.

    qwk_require_variables(<var...>)
]] #
function(qwk_require_variables)
    foreach(_var IN LISTS ARGN)
        if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
            message(FATAL_ERROR "${_var} was not passed to ${CMAKE_CURRENT_LIST_FILE}.")
        endif()
    endforeach()
endfunction()

# A stale makefile can retain paths to a different installation. Only independent
# consumers reset their directories. The reconfiguration stages share the library build.
function(qwk_prepare_work_directory _root _directory _reset)
    get_filename_component(_parent "${_root}" REALPATH)
    get_filename_component(_resolved "${_directory}" REALPATH)
    file(RELATIVE_PATH _child "${_parent}" "${_resolved}")
    get_filename_component(_name "${_directory}" NAME)
    if(NOT _child OR NOT _child STREQUAL _name OR _child STREQUAL ".." OR IS_SYMLINK "${_directory}")
        message(FATAL_ERROR "Expected a direct work directory under ${_parent}, got ${_directory}")
    endif()
    if(_reset)
        file(REMOVE_RECURSE "${_directory}")
    endif()
    file(MAKE_DIRECTORY "${_directory}")
endfunction()

function(qwk_reset_consumer_directory)
    qwk_require_variables(WORK_DIR)
    qwk_prepare_work_directory("${CMAKE_CURRENT_BINARY_DIR}" "${WORK_DIR}" TRUE)
endfunction()

function(qwk_find_installed_config _out _prefix)
    file(GLOB_RECURSE _configs "${_prefix}/*QWindowKitConfig.cmake")
    list(LENGTH _configs _count)
    if(NOT _count EQUAL 1)
        message(FATAL_ERROR "Expected one installed QWindowKit config in ${_prefix}, got ${_configs}")
    endif()
    list(GET _configs 0 _config)
    get_filename_component(_directory "${_config}" DIRECTORY)
    set(${_out} "${_directory}" PARENT_SCOPE)
endfunction()

# Returns the parent toolchain and the configuration selector consumed by its generator.
# The qmake executable uses MAKE_PROGRAM independently of the CMake build tool.
function(qwk_consumer_arguments _out)
    qwk_require_variables(GENERATOR BUILD_CONFIG MULTI_CONFIG)
    set(_args -G "${GENERATOR}")
    if(GENERATOR_PLATFORM)
        list(APPEND _args -A "${GENERATOR_PLATFORM}")
    endif()
    if(GENERATOR_TOOLSET)
        list(APPEND _args -T "${GENERATOR_TOOLSET}")
    endif()
    if(CMAKE_MAKE_TOOL)
        list(APPEND _args "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_TOOL}")
    endif()
    if(CXX_COMPILER)
        list(APPEND _args "-DCMAKE_CXX_COMPILER=${CXX_COMPILER}")
    endif()
    if(MULTI_CONFIG)
        list(APPEND _args "-DCMAKE_CONFIGURATION_TYPES=${BUILD_CONFIG}")
    else()
        list(APPEND _args "-DCMAKE_BUILD_TYPE=${BUILD_CONFIG}")
    endif()
    set(${_out} "${_args}" PARENT_SCOPE)
endfunction()

# Selects the software renderer and the platform plugin for an installed QML consumer.
# On Unix the consumer uses its build RPATH unless a staged library directory is supplied.
function(qwk_prepare_qml_runtime _bin _qt_bin _lib)
    # Both environment variables can expose a module from an unrelated installation.
    unset(ENV{QML_IMPORT_PATH})
    unset(ENV{QML2_IMPORT_PATH})
    set(ENV{QT_QUICK_BACKEND} software)
    if(WIN32)
        set(ENV{PATH} "${_bin};${_qt_bin};$ENV{PATH}")
        set(ENV{QT_QPA_PLATFORM} windows)
    else()
        set(ENV{QT_QPA_PLATFORM} offscreen)
        if(_lib)
            if(APPLE)
                set(ENV{DYLD_LIBRARY_PATH} "${_lib}:$ENV{DYLD_LIBRARY_PATH}")
            else()
                set(ENV{LD_LIBRARY_PATH} "${_lib}:$ENV{LD_LIBRARY_PATH}")
            endif()
        endif()
    endif()
endfunction()

#[[
    Run one step of a consumer build in WORK_DIR, and turn a non-zero exit or a warning into a test
    failure carrying the command and its output. The output is held back until then, since a
    passing test that prints a whole build log buries the ones that did not pass.

    qwk_run_step(<label> <timeout-seconds> <command> [<arg...>])
]] #
function(qwk_run_step _label _timeout)
    if(NOT _timeout MATCHES "^[1-9][0-9]*$" OR _timeout GREATER 300)
        message(FATAL_ERROR "Consumer step timeout must be an integer between 1 and 300 seconds")
    endif()
    execute_process(
        COMMAND ${ARGN}
        WORKING_DIRECTORY "${WORK_DIR}"
        RESULT_VARIABLE _code
        OUTPUT_VARIABLE _out
        ERROR_VARIABLE _err
        TIMEOUT ${_timeout}
    )

    if(NOT "${_code}" STREQUAL "0")
        message(FATAL_ERROR
            "${_label} failed with exit code ${_code}\n"
            "command: ${ARGN}\n"
            "--- output ---\n${_out}\n${_err}"
        )
    endif()
    qwk_check_no_warnings("${_label}" "${_out}\n${_err}")
endfunction()

# Returns the configure command for a staged package, including the exact config path.
# Custom library directories such as lib64 are outside the search path on some hosts.
function(qwk_consumer_configure_command _out _prefix)
    qwk_require_variables(SOURCE_DIR WORK_DIR CXX_COMPILER)
    qwk_find_installed_config(_package_dir "${_prefix}")
    qwk_consumer_arguments(_args)
    set(${_out} "${CMAKE_COMMAND}" -S "${SOURCE_DIR}" -B "${WORK_DIR}/build"
        ${_args} "-DQWindowKit_DIR=${_package_dir}" ${ARGN} PARENT_SCOPE)
endfunction()

function(qwk_build_consumer _timeout)
    qwk_run_step("consumer build" ${_timeout} "${CMAKE_COMMAND}"
        --build "${WORK_DIR}/build" --config "${BUILD_CONFIG}")
endfunction()
