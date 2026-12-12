# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Builds the MSBuild consumer project against a staged install tree.
#
# cmake -D MSBUILD_EXECUTABLE=... -D PROJECT_FILE=... -D QWK_PROPS=... -D WORK_DIR=...
#       -D BUILD_CONFIG=Debug|Release -D QWK_CONFIGURATION=<config> -D PLATFORM=x64 -D QT_PREFIX=...
#       -D USE_WIDGETS=ON|OFF -D USE_QUICK=ON|OFF -D EXPECT_STATIC=ON|OFF
#       -P msbuild/RunBuild.cmake

include("${CMAKE_CURRENT_LIST_DIR}/../testing/ConsumerBuildCommon.cmake")

qwk_require_variables(MSBUILD_EXECUTABLE PROJECT_FILE QWK_PROPS WORK_DIR BUILD_CONFIG
    PLATFORM QT_PREFIX USE_WIDGETS USE_QUICK EXPECT_STATIC QWK_CONFIGURATION
)

qwk_reset_consumer_directory()

# OutDir and IntDir retain forward slashes because a trailing backslash escapes the closing quote.
file(TO_NATIVE_PATH "${QWK_PROPS}" _native_props)
file(TO_NATIVE_PATH "${QT_PREFIX}" _native_qt_prefix)

foreach(_option USE_WIDGETS USE_QUICK EXPECT_STATIC)
    if(${_option})
        set(_${_option} true)
    else()
        set(_${_option} false)
    endif()
endforeach()

qwk_run_step("msbuild" 240 "${MSBUILD_EXECUTABLE}" "${PROJECT_FILE}"
    /nologo
    /verbosity:minimal
    "/p:Configuration=${BUILD_CONFIG}"
    "/p:QwkConfiguration=${QWK_CONFIGURATION}"
    "/p:Platform=${PLATFORM}"
    "/p:QwkProps=${_native_props}"
    "/p:QTDIR=${_native_qt_prefix}"
    "/p:QwkUseWidgets=${_USE_WIDGETS}"
    "/p:QwkUseQuick=${_USE_QUICK}"
    "/p:QwkExpectStatic=${_EXPECT_STATIC}"
    "/p:OutDir=${WORK_DIR}/bin/"
    "/p:IntDir=${WORK_DIR}/obj/"
)
