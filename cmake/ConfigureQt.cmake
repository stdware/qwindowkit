# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# include(cmake/ConfigureQt.cmake)
#
# Resolves dependencies and imports Qt in the common directory of all project targets.
# Requires ReadModule.cmake and the project options. The package template and library targets
# use the same dependency lists. Qt project policies stay local to src/ and examples/.
#]]
# Qt warns about every private module that a project uses unless this is set. QWindowKit uses the
# private modules on purpose.
set(QT_NO_PRIVATE_MODULE_WARNING ON)

set(QWK_QT_MODULES)
set(QWK_PRIVATE_QT_MODULES)
# Resolve each base before its dependents. Private Qt headers do not propagate through
# a public link to another QWindowKit library.
set(_targets ${QWK_ENABLED_MODULES})
if(QWINDOWKIT_BUILD_DESIGNER_PLUGIN)
    list(APPEND _targets Designer)
endif()
set(_resolved)
foreach(_module IN LISTS _targets)
    string(JSON _base GET "${QWK_MANIFEST}" "${_module}" base)
    if(_base AND NOT _base IN_LIST _resolved)
        message(FATAL_ERROR "QWindowKit module ${_module} requires ${_base}")
    endif()
    set(QWK_${_module}_BASE "${_base}")
    qwk_read_module(QWK_${_module}_DIRECT_QT "${_module}" qt)
    set(QWK_${_module}_QT ${QWK_${_base}_QT} ${QWK_${_module}_DIRECT_QT})
    list(APPEND QWK_QT_MODULES ${QWK_${_module}_DIRECT_QT})
    if(_module IN_LIST QWK_ENABLED_MODULES)
        qwk_read_module(QWK_${_module}_DIRECT_PRIVATE "${_module}" private)
        set(QWK_${_module}_PRIVATE ${QWK_${_base}_PRIVATE} ${QWK_${_module}_DIRECT_PRIVATE})
        list(APPEND QWK_PRIVATE_QT_MODULES ${QWK_${_module}_DIRECT_PRIVATE})
    endif()
    list(APPEND _resolved "${_module}")
endforeach()
list(REMOVE_DUPLICATES QWK_PRIVATE_QT_MODULES)

# Imports in src/ alone are invisible to examples and tests.
if(QWINDOWKIT_BUILD_TESTS)
    list(APPEND QWK_QT_MODULES Test)
endif()
list(REMOVE_DUPLICATES QWK_QT_MODULES)
find_package(Qt6 ${QWINDOWKIT_QT_MINIMUM_VERSION} REQUIRED COMPONENTS ${QWK_QT_MODULES})

# Range of Qt versions that the installed package accepts from a consumer: the minor version of
# the build. The libraries use private APIs of Qt, whose classes change between minor versions,
# and a library built with a newer Qt version can require symbols that an older version lacks.
set(QWINDOWKIT_QT_MINOR "${Qt6_VERSION_MAJOR}.${Qt6_VERSION_MINOR}")
math(EXPR _qt_next_minor "${Qt6_VERSION_MINOR} + 1")
set(QWINDOWKIT_QT_PACKAGE_VERSION_RANGE
    "${QWINDOWKIT_QT_MINOR}...<${Qt6_VERSION_MAJOR}.${_qt_next_minor}")

# The libraries run on every macOS version that Qt supports. A plain find_package() of Qt leaves
# the deployment target at the version of the SDK, and qt-cmake sets this default instead. The
# linker warns about a library built for the SDK version if the consumer targets an older version,
# which qmake consumers do through the mkspec of Qt. A value of the caller takes precedence.
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET AND QT_SUPPORTED_MIN_MACOS_VERSION)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "${QT_SUPPORTED_MIN_MACOS_VERSION}")
endif()

set(QWK_QMAKE_EXECUTABLE "${QT_QMAKE_EXECUTABLE}")
if(NOT QWK_QMAKE_EXECUTABLE AND TARGET Qt6::qmake)
    qwk_get_imported_location(Qt6::qmake QWK_QMAKE_EXECUTABLE)
endif()

# Some Qt installations provide versioned private headers without private CMake targets.
# Resolve the fallback once per configuration. A cache entry can retain a previous Qt prefix.
set(QWK_PRIVATE_HEADER_ROOT "${QT_INSTALL_HEADERS}")
foreach(_module IN LISTS QWK_PRIVATE_QT_MODULES)
    if(NOT TARGET Qt6::${_module}Private)
        find_package(Qt6 ${QWINDOWKIT_QT_MINIMUM_VERSION} QUIET COMPONENTS ${_module}Private)
    endif()
    if(NOT TARGET Qt6::${_module}Private AND NOT QWK_PRIVATE_HEADER_ROOT)
        if(NOT QWK_QMAKE_EXECUTABLE)
            message(FATAL_ERROR "The private headers of Qt ${_module} require qmake")
        endif()
        execute_process(COMMAND "${QWK_QMAKE_EXECUTABLE}" -query QT_INSTALL_HEADERS
            OUTPUT_VARIABLE QWK_PRIVATE_HEADER_ROOT OUTPUT_STRIP_TRAILING_WHITESPACE
            TIMEOUT 30 COMMAND_ERROR_IS_FATAL ANY)
    endif()
endforeach()

# Links a private target or adds its versioned headers as system includes.
function(qwk_link_qt_private _target _module)
    if(TARGET Qt6::${_module}Private)
        target_link_libraries(${_target} PRIVATE Qt6::${_module}Private)
        return()
    endif()
    set(_dir "${QWK_PRIVATE_HEADER_ROOT}/Qt${_module}/${Qt6_VERSION}")
    if(NOT IS_DIRECTORY "${_dir}/Qt${_module}/private")
        message(FATAL_ERROR "Missing Qt6::${_module} private headers under ${_dir}")
    endif()
    target_include_directories(${_target} SYSTEM PRIVATE
        "${_dir}" "${_dir}/Qt${_module}" "${_dir}/Qt${_module}/private")
endfunction()
