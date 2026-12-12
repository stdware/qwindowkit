# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

project(QWKQuick
    VERSION ${QWINDOWKIT_VERSION}
    LANGUAGES CXX
)

qwk_add_library(${PROJECT_NAME})

# Qt's registrar produces both the runtime registration and the tooling metadata. The module has
# no plugin, because loading the library registers it. The QML files are compiled into the
# resources of the library under the standard prefix /qt/qml.
set(QWindowKit_QML_IMPORT_PATH "${QWINDOWKIT_BUILD_DIR}/qml" CACHE PATH
    "QWindowKit QML tooling import directory" FORCE)

qwk_read_module(_qml_files Quick qml)
string(JSON _qml_version GET "${QWK_MANIFEST}" qmlVersion)
qt6_add_qml_module(${PROJECT_NAME}
    URI QWindowKit
    VERSION "${_qml_version}"
    NO_PLUGIN
    OUTPUT_DIRECTORY "${QWindowKit_QML_IMPORT_PATH}/QWindowKit"
    RESOURCE_PREFIX /qt/qml
    DEPENDENCIES QtQuick
    QML_FILES ${_qml_files}
    OUTPUT_TARGETS _qml_output_targets
)

# A static build places the resource initializers in object libraries, which consumers link
# directly. Building the library alone must also build them, because the installation of the
# library installs their objects.
if(_qml_output_targets)
    add_dependencies(${PROJECT_NAME} ${_qml_output_targets})
endif()

if(QWINDOWKIT_INSTALL)
    # The QML files are part of the library. The module directory receives the metadata and the
    # sources of the QML files, which the QML tools read.
    qt6_query_qml_module(${PROJECT_NAME}
        TARGET_PATH _qml_target_path
        QMLDIR _qml_qmldir
        TYPEINFO _qml_typeinfo
        QML_FILES _qml_files
    )
    install(FILES "${_qml_qmldir}" "${_qml_typeinfo}" ${_qml_files}
        DESTINATION "qml/${_qml_target_path}"
    )

    if(_qml_output_targets)
        # Other build systems cannot import CMake object targets. Compile the same resource
        # references in their consumers, without encoding Qt's generated resource names.
        foreach(_target IN LISTS _qml_output_targets)
            get_target_property(_sources ${_target} SOURCES)
            set_property(TARGET ${PROJECT_NAME} APPEND PROPERTY QWK_INIT_SOURCES ${_sources})
        endforeach()
        qwk_install_libraries(${_qml_output_targets})
    endif()
endif()
