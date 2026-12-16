# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

QWK_MODULE = Quick
include(../../qmake/library.pri)

QML_IMPORT_NAME = QWindowKit
QML_IMPORT_VERSION = $$manifest.qmlVersion
QMLTYPES_FILENAME = QWKQuick.qmltypes
QML_FOREIGN_METATYPES += $$clean_path($$OUT_PWD/../core/qwkcore$${QWK_POSTFIX}_metatypes.json)
# The registrar consumes the output of moc. Treating the JSON as a source file caused
# a missing-input warning on the first configuration of an empty build directory.
qmltyperegistrar_compiler.depends += $$QML_FOREIGN_METATYPES
load(qmltypes)
moc_collect_json.variable_out = QWK_METATYPES
qmltyperegistrar_compiler.input = QWK_METATYPES
qmltyperegistrar_qmltypes.input = QWK_METATYPES

# A linked module has no runtime plugin. The import and the tooling metadata share the same URI.
qmlFiles = $$qwkList(Quick, qml)
include(../../qmake/qml.pri)

qml.path = $$QWK_PREFIX/qml/$$QML_IMPORT_NAME
qml.files = $$qmlFiles $$OUT_PWD/qmldir
types.path = $$qml.path
types.files = $$OUT_PWD/$$QMLTYPES_FILENAME
types.CONFIG += no_check_exist
INSTALLS += qml types
