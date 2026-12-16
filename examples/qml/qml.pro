# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

TARGET = QWKExample_QML
QWK_MODULE = Quick
include(../../qmake/example.pri)
qwkAddSources($$qwkList(Example, sources))
QML_IMPORT_NAME = QWKExample
QML_IMPORT_VERSION = 1.0
qmlFiles = $$qwkList(Example, qml)
include(../../qmake/qml.pri)
