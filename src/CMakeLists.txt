# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

qt6_standard_project_setup(REQUIRES ${QWINDOWKIT_QT_MINIMUM_VERSION})

set(QWINDOWKIT_ENABLED_TARGETS)
set(QWINDOWKIT_ENABLED_SUBDIRECTORIES)
foreach(_module IN LISTS QWK_ENABLED_MODULES)
    string(TOLOWER "${_module}" _directory)
    add_subdirectory("${_directory}")
    qwk_add_initialization(QWK${_module} "${_module}")
    list(APPEND QWINDOWKIT_ENABLED_TARGETS "QWK${_module}")
    list(APPEND QWINDOWKIT_ENABLED_SUBDIRECTORIES "${_directory}")
endforeach()

if(QWINDOWKIT_BUILD_DESIGNER_PLUGIN)
    add_subdirectory(designer)
endif()

# ----------------------------------
# Configurations
# ----------------------------------
# Shares the directory of the forwarding headers of QWKCore, which qwk_sync_headers never empties.
set(_config_header ${QWINDOWKIT_BUILD_INCLUDE_DIR}/QWKCore/qwkconfig.h)

qwk_generate_config_header(${_config_header} FEATURES ${QWK_FEATURES})

# ----------------------------------
# Documentation
# ----------------------------------
if(QWINDOWKIT_BUILD_DOCUMENTATIONS)
    if(NOT DOXYGEN_EXECUTABLE)
        find_package(Doxygen REQUIRED)
    endif()

    set(_install_options)

    if(QWINDOWKIT_INSTALL)
        set(_install_options INSTALL_DIR ${QWINDOWKIT_INSTALL_DOC_DIR})
    endif()

    set(_doc_targets ${QWINDOWKIT_ENABLED_TARGETS})

    set(QWINDOWKIT_DOXYGEN_TAGFILE
        ${QWINDOWKIT_BUILD_DOC_DIR}/${QWINDOWKIT_INSTALL_NAME}_tagfile.xml
        CACHE FILEPATH "QWindowKit doxygen tag file path" FORCE
    )

    # Q_SIGNALS and Q_SLOTS are defined as themselves, so that Doxygen receives the tokens it
    # recognizes as signal and slot sections instead of their expansion by the Qt headers. The
    # Qt and QML macros expand to nothing, because their expansions are member declarations that
    # Doxygen misreads. The documents linked from the main page are part of the input, so that
    # Doxygen resolves the links.
    qwk_add_doxygen_docs(QWindowKit_RunDoxygen
        NAME "QWindowKit"
        DESCRIPTION "${QWINDOWKIT_DESCRIPTION}"
        MAINPAGE ../docs/doxygen/Reference.md
        OUTPUT_DIR ${QWINDOWKIT_BUILD_DOC_DIR}
        INPUT
            ${QWINDOWKIT_ENABLED_SUBDIRECTORIES}
            ../docs/UserManual.md
            ../docs/UserManual.zh-CN.md
            ../docs/Migration.md
            ../docs/Migration.zh-CN.md
            ../CHANGELOG.md
            ../docs/CHANGELOG.zh-CN.md
        TARGETS ${_doc_targets}
        PREDEFINED
            Q_SIGNALS=Q_SIGNALS
            Q_SLOTS=Q_SLOTS
            Q_OBJECT=
            Q_GADGET=
            Q_DECLARE_TR_FUNCTIONS=
            "QML_NAMED_ELEMENT(name)="
        TAGFILE "${QWINDOWKIT_DOXYGEN_TAGFILE}"
        ${_install_options}
    )
endif()

# ----------------------------------
# Install
# ----------------------------------
if(QWINDOWKIT_INSTALL)
    qwk_add_install_package_rule()

    install(FILES ${_config_header} DESTINATION ${QWINDOWKIT_INSTALL_INCLUDE_DIR}/QWKCore)

    qwk_add_consumer_metadata(${QWINDOWKIT_ENABLED_TARGETS})

    qwk_add_msbuild_integration(
        TEMPLATE ../share/msbuild/QWindowKit.props.in
        BUILD_DIR ${QWINDOWKIT_BUILD_DATA_DIR}/msbuild
        INSTALL_DIR ${QWINDOWKIT_INSTALL_DATA_DIR}/msbuild
        TARGETS ${QWINDOWKIT_ENABLED_TARGETS}
    )
endif()
