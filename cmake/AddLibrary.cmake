# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Adds a library target of QWindowKit, together with its export macros, its output directories,
# its installation rule, its Windows version resource and its alias.
#
# qwk_add_library(QWK<module> [LINKS_PRIVATE <libs...>] [INCLUDE_PRIVATE <dirs...>])
#
# The module manifest supplies platform sources, Qt dependencies and private Qt headers.
# UI modules link Core publicly. The module name determines the export name, the alias and
# the QWK_<MODULE> macro prefix. Shared builds use the project major version as SONAME.
# QWINDOWKIT_INSTALL controls library, debug symbol and public header installation.
# Requires the root build settings, qwk_module_sources, ConfigureQt.cmake,
# qwk_add_win_rc, qwk_install_libraries and qwk_sync_headers.
#]]
function(qwk_add_library _target)
    set(options)
    set(oneValueArgs)
    set(multiValueArgs LINKS_PRIVATE INCLUDE_PRIVATE)
    cmake_parse_arguments(FUNC "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
    if(FUNC_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "qwk_add_library: unknown arguments: ${FUNC_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT _target MATCHES "^QWK(.+)$")
        message(FATAL_ERROR "Invalid QWindowKit library target '${_target}'")
    endif()
    set(_name "${CMAKE_MATCH_1}")
    string(TOUPPER "QWK_${_name}" _macro_prefix)
    qwk_module_sources(_sources "${_name}")
    set(_qt "${QWK_${_name}_QT}")
    list(TRANSFORM _qt PREPEND "Qt6::" OUTPUT_VARIABLE _qt_targets)

    if(QWINDOWKIT_BUILD_STATIC)
        add_library(${_target} STATIC)
        set(_static_definition "${_macro_prefix}_STATIC")
        target_compile_definitions(${_target} PUBLIC ${_static_definition})
        set_property(TARGET ${_target} PROPERTY QWK_STATIC_DEFINITION "${_static_definition}")
    else()
        add_library(${_target} SHARED)

        # The SONAME carries the major version, which changes with every incompatible binary
        # interface, so that an application built with one major version never loads another.
        set(_version
            "${QWindowKit_VERSION_MAJOR}.${QWindowKit_VERSION_MINOR}.${QWindowKit_VERSION_PATCH}")
        set_target_properties(${_target} PROPERTIES
            VERSION "${_version}"
            SOVERSION "${QWindowKit_VERSION_MAJOR}"
        )
    endif()

    target_compile_definitions(${_target} PRIVATE ${_macro_prefix}_LIBRARY)

    target_sources(${_target} PRIVATE ${_sources})
    target_compile_features(${_target} PUBLIC cxx_std_20)
    target_include_directories(${_target} PRIVATE . ${FUNC_INCLUDE_PRIVATE})
    # Keep the UI dependency before the Qt archives that resolve Core's symbols.
    if(QWK_${_name}_BASE)
        target_link_libraries(${_target} PUBLIC QWK${QWK_${_name}_BASE})
    endif()
    target_link_libraries(${_target} PRIVATE ${FUNC_LINKS_PRIVATE} PUBLIC ${_qt_targets})
    foreach(_module IN LISTS QWK_${_name}_PRIVATE)
        qwk_link_qt_private(${_target} ${_module})
    endforeach()

    set_target_properties(${_target} PROPERTIES
        EXPORT_NAME "${_name}"
        AUTORCC TRUE
        RUNTIME_OUTPUT_DIRECTORY ${QWINDOWKIT_BUILD_RUNTIME_DIR}
        LIBRARY_OUTPUT_DIRECTORY ${QWINDOWKIT_BUILD_LIBRARY_DIR}
        ARCHIVE_OUTPUT_DIRECTORY ${QWINDOWKIT_BUILD_LIBRARY_DIR}
    )

    if(QWINDOWKIT_INSTALL)
        qwk_install_libraries(${_target})
    endif()

    target_include_directories(${_target} PUBLIC
        $<BUILD_INTERFACE:${QWINDOWKIT_BUILD_INCLUDE_DIR}>
    )

    if(QWINDOWKIT_INSTALL)
        target_include_directories(${_target} PUBLIC
            $<INSTALL_INTERFACE:${QWINDOWKIT_INSTALL_INCLUDE_DIR}>
        )
    endif()

    qwk_add_win_rc(${_target}
        NAME ${QWINDOWKIT_INSTALL_NAME}
        DESCRIPTION "${QWINDOWKIT_DESCRIPTION}"
        COPYRIGHT "${QWINDOWKIT_COPYRIGHT}"
    )

    set(_install_headers)
    if(QWINDOWKIT_INSTALL)
        set(_install_headers "${QWINDOWKIT_INSTALL_INCLUDE_DIR}")
    endif()
    qwk_sync_headers(${_target}
        BUILD_DIR "${QWINDOWKIT_BUILD_INCLUDE_DIR}"
        INSTALL_DIR "${_install_headers}"
    )
    add_library(${QWINDOWKIT_INSTALL_NAMESPACE}::${_name} ALIAS ${_target})
endfunction()
