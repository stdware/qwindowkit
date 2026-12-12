# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Registers the tests of the CMake package that require no consumer build of a program, and the
# component cases. Included by tests/buildsystems/CMakeLists.txt, which sets _prefix and
# _qt_prefix.

# The install tree contains the public headers alone.
add_test(NAME buildsystems.publicheaders
    COMMAND ${CMAKE_COMMAND}
    "-DINCLUDE_DIR=${_prefix}/${QWINDOWKIT_INSTALL_INCLUDE_DIR}"
    "-DMODULES=${QWK_ENABLED_MODULES}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/package/CheckPublicHeaders.cmake")
set_tests_properties(buildsystems.publicheaders PROPERTIES
    FIXTURES_REQUIRED qwk_install_tree TIMEOUT 60 LABELS "cmake;install")

# The package most callers use. It needs no tool of its own, only somewhere to find Qt, since that
# is what `QWindowKitConfig.cmake` looks for before it hands out a target.
if(_qt_prefix)
    foreach(_case IN LISTS QWK_COMPONENT_CASES)
        add_test(NAME buildsystems.components.${_case}
            COMMAND ${CMAKE_COMMAND}
            "-DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/package/component-consumer"
            "-DINSTALL_PREFIX=${_prefix}"
            "-DQT_PREFIX=${_qt_prefix}"
            "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/components-${_case}-$<CONFIG>"
            ${QWK_TEST_TOOLCHAIN}
            "-DUSE_WIDGETS=${QWINDOWKIT_BUILD_WIDGETS}" "-DUSE_QUICK=${QWINDOWKIT_BUILD_QUICK}"
            "-DCASE=${_case}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/package/RunComponentCase.cmake")
        set_tests_properties(buildsystems.components.${_case} PROPERTIES
            FIXTURES_REQUIRED qwk_install_tree TIMEOUT 420 LABELS "cmake;install;components")
    endforeach()
endif()
