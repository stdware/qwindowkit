# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Registers the MSBuild consumer build. Included by tests/buildsystems/CMakeLists.txt, which sets
# _prefix and _qt_prefix.

# The application defines Debug and Release. The property sheet selects the exact library
# configuration, including RelWithDebInfo and MinSizeRel.
set(_msbuild_config $<IF:$<CONFIG:Debug>,Debug,Release>)

if(MSVC)
    find_program(QWINDOWKIT_TEST_MSBUILD_EXECUTABLE NAMES MSBuild MSBuild.exe
        HINTS "$ENV{VSINSTALLDIR}/MSBuild/Current/Bin"
    )
    mark_as_advanced(QWINDOWKIT_TEST_MSBUILD_EXECUTABLE)
else()
    set(QWINDOWKIT_TEST_MSBUILD_EXECUTABLE)
endif()

if(QWINDOWKIT_TEST_MSBUILD_EXECUTABLE AND QWK_MSBUILD_PLATFORM AND _qt_prefix)
    add_test(NAME buildsystems.msbuild
        COMMAND ${CMAKE_COMMAND}
        -D "MSBUILD_EXECUTABLE=${QWINDOWKIT_TEST_MSBUILD_EXECUTABLE}"
        -D "PROJECT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/msbuild/consumer.vcxproj"
        -D "QWK_PROPS=${_prefix}/${QWINDOWKIT_INSTALL_DATA_DIR}/msbuild/QWindowKit.props"
        -D "WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/msbuild-$<CONFIG>"
        -D "BUILD_CONFIG=${_msbuild_config}"
        -D "QWK_CONFIGURATION=$<CONFIG>"
        -D "PLATFORM=${QWK_MSBUILD_PLATFORM}"
        -D "QT_PREFIX=${_qt_prefix}"
        -D "USE_WIDGETS=${QWINDOWKIT_BUILD_WIDGETS}"
        -D "USE_QUICK=${QWINDOWKIT_BUILD_QUICK}"
        -D "EXPECT_STATIC=${QWINDOWKIT_BUILD_STATIC}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/msbuild/RunBuild.cmake"
    )
    set_tests_properties(buildsystems.msbuild PROPERTIES FIXTURES_REQUIRED qwk_install_tree TIMEOUT 300)
elseif(MSVC)
    message(STATUS "MSBuild or the Qt prefix was not found, skipping the MSBuild build system test")
endif()
