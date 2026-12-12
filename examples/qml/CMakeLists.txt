# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

project(QWKExample_QML LANGUAGES CXX)

qwk_add_example(${PROJECT_NAME} Quick Example)

# The QML tools of the build resolve the module QWindowKit in the build tree through the import
# path. The resource prefix is the standard prefix /qt/qml, as in QWKQuick.
qwk_read_module(_qml_files Example qml)
qt6_add_qml_module(${PROJECT_NAME}
    URI QWKExample
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    IMPORT_PATH "${QWindowKit_QML_IMPORT_PATH}"
    QML_FILES ${_qml_files}
)
