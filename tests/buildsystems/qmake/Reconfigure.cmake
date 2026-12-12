# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.21)

include("${CMAKE_CURRENT_LIST_DIR}/../testing/ConsumerBuildCommon.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../Cases.cmake")
qwk_require_variables(SOURCE_DIR TEST_ROOT BUILD_CONFIG MULTI_CONFIG STAGE GENERATOR QT_PREFIX
    QMAKE_EXECUTABLE MAKE_PROGRAM)
if(NOT BUILD_CONFIG MATCHES "^(Debug|Release|RelWithDebInfo|MinSizeRel)$" OR
   NOT STAGE IN_LIST QWK_RECONFIGURE_STAGES)
    message(FATAL_ERROR "Unexpected reconfiguration stage/configuration")
endif()

# Resolve the generated work directory before any cleanup. Never clean the caller's
# project/build root, or follow a work-directory junction outside that root.
get_filename_component(_test_root "${TEST_ROOT}" REALPATH)
set(_root "${_test_root}/qmake-reconfigure-${BUILD_CONFIG}")
set(_reset OFF)
if(STAGE STREQUAL "prepare")
    set(_reset ON)
endif()
qwk_prepare_work_directory("${_test_root}" "${_root}" "${_reset}")
set(WORK_DIR "${_root}")
set(_build "${_root}/build")
if(STAGE MATCHES "^build_")
    # A real cold library build gets its own deadline, separate from configuration
    # and consumption. No substitutes for the libraries or their install rules.
    set(_build_core QWKCore)
    set(_build_widgets QWKWidgets)
    set(_build_quick QWKQuick)
    qwk_run_step("Initial library build" 300 "${CMAKE_COMMAND}" --build "${_build}"
        --config "${BUILD_CONFIG}" --parallel 4 --target ${_${STAGE}})
    return()
endif()
set(_prefix "${_root}/install-${STAGE}")
set(_widgets OFF)
set(_quick OFF)
set(_modules core)
set(_targets QWKCore)
foreach(_ui Widgets Quick)
    string(TOLOWER "${_ui}" _name)
    if(STAGE STREQUAL _name OR STAGE MATCHES "^(prepare|all|restored)$")
        set(_${_name} ON)
        list(APPEND _modules "${_name}")
        list(APPEND _targets QWK${_ui})
    endif()
endforeach()

qwk_consumer_arguments(_config_argument)
# The nested build has exactly one configuration. CMake reported an unused cache
# variable when a Debug postfix was passed to a Release-only build.
if(BUILD_CONFIG STREQUAL "Debug")
    list(APPEND _config_argument "-DCMAKE_DEBUG_POSTFIX=${DEBUG_POSTFIX}")
endif()
qwk_run_step("configure ${STAGE}" 60 "${CMAKE_COMMAND}" -S "${SOURCE_DIR}" -B "${_build}"
    ${_config_argument} "-DCMAKE_PREFIX_PATH=${QT_PREFIX}"
    "-DQWINDOWKIT_BUILD_STATIC=${BUILD_STATIC}"
    "-DQWINDOWKIT_BUILD_WIDGETS=${_widgets}" "-DQWINDOWKIT_BUILD_QUICK=${_quick}"
    -DQWINDOWKIT_BUILD_TESTS=OFF -DQWINDOWKIT_BUILD_EXAMPLES=OFF
    -DQWINDOWKIT_BUILD_DOCUMENTATIONS=OFF -DQWINDOWKIT_INSTALL=ON
    "-DCMAKE_INSTALL_PREFIX=${_prefix}"
    -DCMAKE_INSTALL_DATADIR=custom/data -DCMAKE_INSTALL_LIBDIR=custom/lib
    -DCMAKE_INSTALL_BINDIR=custom/bin -DCMAKE_INSTALL_INCLUDEDIR=custom/include)

if(STAGE STREQUAL "prepare")
    return()
endif()

qwk_run_step("build ${STAGE}" 120 "${CMAKE_COMMAND}" --build "${_build}"
    --config "${BUILD_CONFIG}" --parallel 4 --target ${_targets})
# Every stage installs into a fresh directory. Preserve stale files in the shared
# build output: they are the regression trigger, and must not be removed by a fix.
if(EXISTS "${_prefix}")
    message(FATAL_ERROR "Expected a new install prefix: ${_prefix}")
endif()
qwk_run_step("install ${STAGE}" 30 "${CMAKE_COMMAND}" --install "${_build}"
    --config "${BUILD_CONFIG}" --prefix "${_prefix}")
set(QWK_INTEGRATION_DIR "${_prefix}/custom/data/QWindowKit/integration")
set(_pri_dir "${QWK_INTEGRATION_DIR}/mkspecs/modules")
file(GLOB _actual RELATIVE "${_pri_dir}" "${_pri_dir}/*.pri")
set(_expected)
foreach(_target IN LISTS _targets)
    string(TOLOWER "${_target}" _key)
    list(APPEND _expected "qt_lib_${_key}.pri")
endforeach()
list(SORT _actual)
list(SORT _expected)
if(NOT _actual STREQUAL _expected)
    message(FATAL_ERROR "${STAGE}: expected pri files '${_expected}', got '${_actual}'")
endif()
foreach(_target QWKCore QWKWidgets QWKQuick)
    # Include versioned Unix shared libraries, archives, import libraries and DLLs.
    file(GLOB _libraries "${_prefix}/custom/lib/*${_target}*"
        "${_prefix}/custom/bin/*${_target}*")
    if(_target IN_LIST _targets)
        if(NOT _libraries)
            message(FATAL_ERROR "${STAGE}: missing installed library for ${_target}")
        endif()
    elseif(_libraries)
        message(FATAL_ERROR "${STAGE}: disabled module libraries installed: ${_libraries}")
    endif()
endforeach()
if(STAGE STREQUAL "core")
    foreach(_target QWKWidgets QWKQuick)
        string(TOLOWER "${_target}" _key)
        if(NOT EXISTS "${_build}/out/share/QWindowKit/integration/mkspecs/modules/qt_lib_${_key}.pri")
            message(FATAL_ERROR "Missing stale build artifact for regression: qt_lib_${_key}.pri")
        endif()
    endforeach()
endif()

set(INSTALL_PREFIX "${_prefix}")
set(PROJECT_FILE "${CMAKE_CURRENT_LIST_DIR}/consumer.pro")
set(WORK_DIR "${_test_root}/qmake-consumer-${BUILD_CONFIG}-${STAGE}")
set(QWK_MODULES "${_modules}")
include("${CMAKE_CURRENT_LIST_DIR}/RunBuild.cmake")
message(STATUS "${STAGE}: installed exactly ${_expected}; qmake consumer linked successfully")
