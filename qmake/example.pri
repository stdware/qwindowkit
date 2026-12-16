# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

TEMPLATE = app
include(target.pri)
DESTDIR = $$QWK_OUT/bin
HEADERS += ../shared/windowoptions.h
RESOURCES += ../shared/resources/shared.qrc
win32: RC_ICONS = ../shared/resources/app/example.ico
macx: ICON = ../shared/resources/app/example.icns
unix: QMAKE_RPATHDIR += $$QWK_OUT/lib
QWK_LINKS = $$qwkHierarchy($$QWK_MODULE)
SOURCES += $$qwkInitialization($$QWK_MODULE)
include(links.pri)
