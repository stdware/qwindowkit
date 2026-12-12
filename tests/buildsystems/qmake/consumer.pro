# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# QMAKEPATH identifies the installed module descriptors before evaluation of this project.

TEMPLATE = app
TARGET = qwk_qmake_consumer

CONFIG += console c++20
CONFIG -= app_bundle

# One configuration per invocation. `debug_and_release` is on by default for the MSVC mkspecs, and
# would have the make tool build both, while only the one QWindowKit was built in has libraries
# installed to link against.
CONFIG -= debug_and_release debug_and_release_target

QT += core gui

# Classify the Qt headers as external, as in a CMake consumer. Qt 6.11.0 triggers C5240
# in qarraydata.h with MSVC 19.52. The installed QWindowKit headers retain the project level.
msvc:!clang_cl: QMAKE_CXXFLAGS += /external:W0 /external:I$$shell_quote($$shell_path($$[QT_INSTALL_HEADERS]))

# Each UI module has a dependency on qwkcore.
!contains(QWK_MODULES, widgets):!contains(QWK_MODULES, quick): QT += qwkcore
contains(QWK_MODULES, widgets) {
    QT += qwkwidgets
    DEFINES += CONSUMER_USE_WIDGETS
}
contains(QWK_MODULES, quick) {
    QT += qwkquick
    DEFINES += CONSUMER_USE_QUICK
}

contains(CONFIG, qwk_pure_qml) {
    contains(QWK_MODULES, widgets): DEFINES += QWK_WIDGET_HOST
    SOURCES += $$PWD/../../qmltypes/consumer/import.cpp
} else {
    SOURCES += $$PWD/../consumer.cpp
}
