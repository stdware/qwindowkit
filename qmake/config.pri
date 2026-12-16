# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

CONFIG -= debug_and_release debug_and_release_target build_all
QWK_ROOT = $$clean_path($$PWD/..)
QWK_BUILD = $$OUT_PWD
!equals(TEMPLATE, subdirs): QWK_BUILD = $$clean_path($$OUT_PWD/../..)
QWK_OUT = $$QWK_BUILD/out
# NMake requires explicit compilation rules for source directories containing spaces.
msvc:contains(QWK_ROOT, ".* .*"): CONFIG += no_batch
isEmpty(QWK_PREFIX): QWK_PREFIX = $$QWK_BUILD/install
QWK_PREFIX = $$absolute_path($$QWK_PREFIX, $$QWK_BUILD)

include(manifest.pri)

QWK_MODULES = Core
uiModules = $$qwkList(uiModules)
for(module, uiModules):qwkEnabled($$module): QWK_MODULES += $$module

defineReplace(qwkStaticDefinition) {
    qwk_static: return(QWK_$$upper($$1)_STATIC)
    return()
}

QWK_PLATFORM = linux
win32: QWK_PLATFORM = windows
macx: QWK_PLATFORM = macos
QWK_POSTFIX =
msvc:CONFIG(debug, debug|release): QWK_POSTFIX = d
QWK_SYSTEM =
QWK_FRAMEWORKS =
win32: QWK_SYSTEM = $$qwkList(Core, system)
macx: QWK_FRAMEWORKS = $$qwkList(Core, frameworks)

defineReplace(qwkLibrary) {
    name = QWK$${1}$${QWK_POSTFIX}
    win32|qwk_static: return($${QMAKE_PREFIX_STATICLIB}$${name}.$${QMAKE_EXTENSION_STATICLIB})
    return($${QMAKE_PREFIX_SHLIB}$${name}.$${QMAKE_EXTENSION_SHLIB})
}

# Returns the registration sources required by a consumer of the selected module.
defineReplace(qwkInitialization) {
    equals(1, Core): return()
    sources = $$QWK_ROOT/share/$$eval(manifest.$${1}.initializer)
    equals(1, Quick):qwk_static: sources += $$QWK_ROOT/qmake/quickresource.cpp
    return($$sources)
}
