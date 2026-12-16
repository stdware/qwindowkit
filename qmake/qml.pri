# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

resourcePath = /qt/qml/$$QML_IMPORT_NAME
directory = "module $$QML_IMPORT_NAME"
# Qt 6.9 through 6.11 have no qmldir export directive.
versionAtLeast(QT_VERSION, 6.12): directory += "export $$QML_IMPORT_VERSION"
directory += "depends QtQuick" "prefer :$$resourcePath/"
!isEmpty(QMLTYPES_FILENAME): directory += "typeinfo $$QMLTYPES_FILENAME"
for(file, qmlFiles) {
    type = $$section(file, ., 0, 0)
    directory += "$$type $$QML_IMPORT_VERSION $$file"
}
!write_file($$OUT_PWD/qmldir, directory): error("Cannot generate qmldir")
$${QML_IMPORT_NAME}.files = $$qmlFiles $$OUT_PWD/qmldir
$${QML_IMPORT_NAME}.prefix = $$resourcePath
RESOURCES += $$QML_IMPORT_NAME
