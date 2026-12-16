# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

TEMPLATE = lib
include(target.pri)
CONFIG += hide_symbols no_private_qt_headers_warning
CONFIG -= create_prl create_pc
INCLUDEPATH += $$_PRO_FILE_PWD_
QWK_FILES = $$qwkList($$QWK_MODULE, sources)
!equals(QWK_MODULE, Designer) {
    QWK_FILES += $$qwkList($$QWK_MODULE, $$QWK_PLATFORM)
    privateModules = $$qwkQtModules($$QWK_MODULE, private)
    for(module, privateModules): QT += $$lower($$module)-private
}
qwkAddSources($$QWK_FILES)

QWK_LINKS = $$qwkHierarchy($$QWK_MODULE)
QWK_LINKS -= $$QWK_MODULE
equals(QWK_MODULE, Designer) {
    CONFIG += plugin
    TARGET = QWKDesignerPlugin$${QWK_POSTFIX}
    DESTDIR = $$QWK_OUT/plugins/designer
    target.path = $$QWK_PREFIX/plugins/designer
} else {
    TARGET = QWK$${QWK_MODULE}$${QWK_POSTFIX}
    VERSION = $$section(manifest.version, ., 0, 2)
    win32: CONFIG += skip_target_version_ext
    DEFINES += QWK_$$upper($$QWK_MODULE)_LIBRARY
    DESTDIR = $$QWK_OUT/lib
    target.path = $$QWK_PREFIX/lib
    qwk_static {
        CONFIG += staticlib
        # An installed static archive must retain its debug types outside the build tree.
        msvc:CONFIG(debug, debug|release) {
            QMAKE_CXXFLAGS_DEBUG -= -Zi /Zi
            QMAKE_CXXFLAGS_DEBUG += -Z7
        }
        DEFINES += $$qwkStaticDefinition($$QWK_MODULE)
    } else {
        CONFIG += shared
        win32 {
            DLLDESTDIR = $$QWK_OUT/bin
            target.CONFIG += no_dll
            dll.path = $$QWK_PREFIX/bin
            dll.files = $$DESTDIR/$${TARGET}.dll
            msvc:CONFIG(debug, debug|release): dll.files += $$DESTDIR/$${TARGET}.pdb
            dll.CONFIG += no_check_exist
            INSTALLS += dll
        }
        macx: QMAKE_SONAME_PREFIX = @rpath
        unix:!macx: QMAKE_RPATHDIR += .
    }

    include(headers.pri)
}
INSTALLS += target

include(links.pri)
