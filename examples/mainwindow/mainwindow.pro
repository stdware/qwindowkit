# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

TARGET = QWKExample_MainWindow
QWK_MODULE = Widgets
include(../../qmake/example.pri)
qwkAddSources($$qwkList(MainWindow, sources))
RESOURCES += mainwindow.qrc
