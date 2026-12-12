# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Registers the CMake consumer build. Included by tests/buildsystems/CMakeLists.txt, which sets
# _prefix and _qt_prefix.

if(_qt_prefix)
    add_test(NAME buildsystems.cmake
        COMMAND ${CMAKE_COMMAND}
        -D "SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/cmake/consumer"
        -D "INSTALL_PREFIX=${_prefix}"
        -D "QT_PREFIX=${_qt_prefix}"
        -D "WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/cmake-$<CONFIG>"
        ${QWK_TEST_TOOLCHAIN}
        -D "USE_WIDGETS=${QWINDOWKIT_BUILD_WIDGETS}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunBuild.cmake"
    )
    set_tests_properties(buildsystems.cmake PROPERTIES FIXTURES_REQUIRED qwk_install_tree TIMEOUT 420)
else()
    message(STATUS "The Qt prefix was not found, skipping the CMake build system test")
endif()
