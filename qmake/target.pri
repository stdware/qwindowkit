# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Shared compiler settings for libraries, plugins and examples.
include(config.pri)
CONFIG += c++20
DEFINES += QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII QT_NO_KEYWORDS \
    QT_DISABLE_DEPRECATED_UP_TO=$$manifest.deprecated
win32: DEFINES += WIN32_LEAN_AND_MEAN NOMINMAX _USE_MATH_DEFINES WINVER=0x0A00 _WIN32_WINNT=0x0A00
msvc {
    QMAKE_CXXFLAGS += /utf-8
    !clang_cl: QMAKE_CXXFLAGS += /external:W0 /external:I$$shell_quote($$shell_path($$[QT_INSTALL_HEADERS]))
}

INCLUDEPATH += $$QWK_OUT/include

QT =
qtModules = $$qwkQtModules($$QWK_MODULE, qt)
for(module, qtModules): QT *= $$lower($$module)
