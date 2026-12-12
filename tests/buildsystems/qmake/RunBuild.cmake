# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Builds the qmake consumer project against a staged install tree.
#
# cmake -D QMAKE_EXECUTABLE=... -D MAKE_PROGRAM=... -D INSTALL_PREFIX=... -D PROJECT_FILE=...
#       -D WORK_DIR=... -D BUILD_CONFIG=<configuration> -D QWK_MODULES=... -P qmake/RunBuild.cmake

include("${CMAKE_CURRENT_LIST_DIR}/../testing/ConsumerBuildCommon.cmake")

qwk_require_variables(QMAKE_EXECUTABLE MAKE_PROGRAM INSTALL_PREFIX PROJECT_FILE WORK_DIR
    BUILD_CONFIG QWK_MODULES
)

qwk_reset_consumer_directory()

# qmake takes a list as a whitespace separated value.
string(REPLACE ";" " " _modules "${QWK_MODULES}")
set(_qmake_args)
if(QMAKE_SPEC)
    list(APPEND _qmake_args -spec "${QMAKE_SPEC}")
endif()
if(BUILD_CONFIG STREQUAL "Debug")
    set(_mode debug)
else()
    set(_mode release)
endif()
if(NOT DEFINED QWK_INTEGRATION_DIR)
    set(QWK_INTEGRATION_DIR "${INSTALL_PREFIX}/share/QWindowKit/integration")
endif()
set(ENV{QMAKEPATH} "${QWK_INTEGRATION_DIR}")

if(STAGE STREQUAL "quick")
    list(APPEND _qmake_args "CONFIG+=qwk_pure_qml")
endif()

qwk_run_step("qmake" 60 "${QMAKE_EXECUTABLE}" "${PROJECT_FILE}"
    "QWK_CONFIGURATION=${BUILD_CONFIG}"
    "QWK_MODULES=${_modules}"
    "CONFIG+=${_mode}"
    ${_qmake_args}
)

qwk_run_step("make" 240 "${MAKE_PROGRAM}")

# An executable without QWK symbols also needs the QML files of a static library.
if(STAGE STREQUAL "quick")
    get_filename_component(_qt_bin "${QMAKE_EXECUTABLE}" DIRECTORY)
    set(_program "${WORK_DIR}/qwk_qmake_consumer")
    if(WIN32)
        string(APPEND _program ".exe")
    endif()
    qwk_prepare_qml_runtime("${INSTALL_PREFIX}/custom/bin" "${_qt_bin}" "${INSTALL_PREFIX}/custom/lib")
    qwk_run_step("pure QML import" 30 "${_program}")
endif()
