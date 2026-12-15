# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Nested configurations of the consumer tests use the generator of this build and select the
# configuration with the variable that the generator reads.
get_property(QWINDOWKIT_TEST_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT QWINDOWKIT_TEST_MULTI_CONFIG)
    set(QWINDOWKIT_TEST_MULTI_CONFIG OFF)
endif()

# All nested CMake consumers use the generator and toolchain of the tested libraries.
set(QWK_TEST_TOOLCHAIN
    "-DBUILD_CONFIG=$<CONFIG>"
    "-DMULTI_CONFIG=${QWINDOWKIT_TEST_MULTI_CONFIG}"
    "-DGENERATOR=${CMAKE_GENERATOR}"
    "-DGENERATOR_PLATFORM=${CMAKE_GENERATOR_PLATFORM}"
    "-DGENERATOR_TOOLSET=${CMAKE_GENERATOR_TOOLSET}"
    "-DCMAKE_MAKE_TOOL=${CMAKE_MAKE_PROGRAM}"
    "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}"
)

add_test(NAME testpolicy.timeouts
    COMMAND ${CMAKE_COMMAND}
        "-DBUILD_DIR=${PROJECT_BINARY_DIR}"
        "-DBUILD_CONFIG=$<CONFIG>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckTimeouts.cmake")
set_tests_properties(testpolicy.timeouts PROPERTIES TIMEOUT 60 LABELS infrastructure)

add_test(NAME testpolicy.diagnostics
    COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckDiagnostics.cmake")
set_tests_properties(testpolicy.diagnostics PROPERTIES TIMEOUT 60 LABELS infrastructure)

include(TestTargets.cmake)

add_subdirectory(unit)
add_subdirectory(buildsystems)

if(QWINDOWKIT_BUILD_WIDGETS OR QWINDOWKIT_BUILD_QUICK)
    add_subdirectory(fallbackcursor)
endif()

if(WIN32 AND QWINDOWKIT_BUILD_WIDGETS AND NOT QWINDOWKIT_FORCE_QT_BACKEND)
    add_subdirectory(windows)
endif()

if(APPLE AND QWINDOWKIT_BUILD_WIDGETS AND NOT QWINDOWKIT_FORCE_QT_BACKEND)
    add_subdirectory(cocoa)
endif()

if(QWINDOWKIT_BUILD_QUICK AND QWINDOWKIT_INSTALL)
    add_subdirectory(qmltypes)
endif()

if(QWINDOWKIT_BUILD_DESIGNER_PLUGIN)
    add_subdirectory(designer)
endif()

if(WIN32 AND QWINDOWKIT_BUILD_WIDGETS)
    add_subdirectory(widgetborder)
endif()

if(WIN32 AND QWINDOWKIT_BUILD_QUICK)
    add_subdirectory(quickborder)
endif()
