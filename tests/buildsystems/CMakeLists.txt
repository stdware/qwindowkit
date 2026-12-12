# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Each consumer builds against the staged installation. The CMake package, qmake modules
# and MSBuild property sheets must provide the public headers and the enabled libraries.
# An unavailable build tool excludes only the corresponding consumer.

if(NOT QWINDOWKIT_INSTALL)
    message(STATUS "QWINDOWKIT_INSTALL is off, skipping the build system tests")
    return()
endif()

set(_prefix ${CMAKE_CURRENT_BINARY_DIR}/prefix)

# Every consumer builds against this, rather than against CMAKE_INSTALL_PREFIX, so that running
# the tests never writes outside the build tree.
add_test(NAME buildsystems.install
    COMMAND ${CMAKE_COMMAND} --install ${PROJECT_BINARY_DIR}
    --prefix ${_prefix} --config $<CONFIG>
)
set_tests_properties(buildsystems.install PROPERTIES FIXTURES_SETUP qwk_install_tree TIMEOUT 60)

list(TRANSFORM QWK_ENABLED_MODULES TOLOWER OUTPUT_VARIABLE _modules)

# ----------------------------------
# Qt
# ----------------------------------
set(_qmake_executable "${QWK_QMAKE_EXECUTABLE}")
set(_qmake_prefix)

# A qmake that fails to answer a query is unusable for the qmake test as well. The query failure is
# therefore a warning that skips the qmake test instead of a configure error. The CI check of the
# registered tests reports the skipped test.
if(_qmake_executable)
    execute_process(
        COMMAND ${_qmake_executable} -query QT_INSTALL_PREFIX
        OUTPUT_VARIABLE _qmake_prefix
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_VARIABLE _qt_query_error
        RESULT_VARIABLE _qt_query_result
        TIMEOUT 30
    )
    if(NOT "${_qt_query_result}" STREQUAL "0")
        message(WARNING "qmake prefix query failed (${_qt_query_result}): ${_qt_query_error}\n"
            "The qmake build system test is skipped.")
        set(_qmake_executable)
        set(_qmake_prefix)
    endif()
endif()

# The Qt prefix locates Qt for the CMake and MSBuild consumers. QT6_INSTALL_PREFIX is set by the
# Qt 6 package. The derivation from Qt<major>_DIR assumes <prefix>/lib/cmake/Qt<major> and yields
# a wrong prefix for multiarch layouts such as /usr/lib/<triplet>/cmake/Qt<major>.
set(_qt_prefix)

if(QT6_INSTALL_PREFIX)
    set(_qt_prefix ${QT6_INSTALL_PREFIX})
elseif(_qmake_prefix)
    set(_qt_prefix ${_qmake_prefix})
elseif(Qt6_DIR)
    get_filename_component(_qt_prefix "${Qt6_DIR}/../../.." ABSOLUTE)
endif()

include(Cases.cmake)
include(qmake/Tests.cmake)
include(msbuild/Tests.cmake)
include(package/Tests.cmake)
include(cmake/Tests.cmake)
