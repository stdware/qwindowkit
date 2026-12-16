# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# The Core project installs the configuration shared by all selected modules.
dataDir = $$QWK_PREFIX/share/QWindowKit
integration.path = $$dataDir/integration
modules.path = $$integration.path/mkspecs/modules
feature.path = $$integration.path/mkspecs/features
feature.files = $$QWK_ROOT/share/qmake/qwindowkit.prf
init.path = $$dataDir/init
# Expands the named fields of an installed metadata template.
defineReplace(qwkExpand) {
    lines = $$eval($$1)
    for(field, 2): lines = $$replace(lines, @$${field}@, "$$eval($$field)")
    return($$lines)
}

templateFile = $$QWK_ROOT/share/qmake/qt_lib.pri.in
metadataFile = $$QWK_ROOT/share/integration.ini.in
QMAKE_INTERNAL_INCLUDED_FILES += $$templateFile $$metadataFile
moduleTemplate = $$cat($$templateFile, lines)
metadata = $$cat($$metadataFile, lines)
globals = $$find(metadata, "^[a-z]")
entry = $$find(metadata, "^@_target@")

_prefix = ../../..
_include = include/QWindowKit
_lib = lib
_init = ../init
_qt = $${QT_MAJOR_VERSION}.$${QT_MINOR_VERSION}
_system =
_frameworks =
qwk_static {
    _system = $$join(QWK_SYSTEM, ;)
    _frameworks = $$join(QWK_FRAMEWORKS, ;)
}
meta = $$qwkExpand(globals, _prefix _include _lib _init _qt _system _frameworks)
for(module, QWK_MODULES) {
    _target = QWK$$module
    _key = $$lower($$_target)
    base = $$eval(manifest.$${module}.base)
    direct = $$qwkList($$module, qt)
    !isEmpty(base): direct = QWK$$base $$direct
    _depends = $$lower($$join(direct, " "))
    descriptor = $$qwkExpand(moduleTemplate, _target _key _depends)
    moduleFile = $$OUT_PWD/qt_lib_$${_key}.pri
    !write_file($$moduleFile, descriptor): error("Cannot generate $$moduleFile")
    modules.files += $$moduleFile
    depends = $$qwkQtModules($$module, qt)
    _library = $$qwkLibrary($$module)
    _modules = $$join(depends, ;)
    _definition = $$qwkStaticDefinition($$module)
    _sources =
    registrations = $$qwkInitialization($$module)
    for(file, registrations) {
        _sources += $$basename(file)
        init.files += $$file
    }
    _sources = $$join(_sources, ;)
    meta += $$qwkExpand(entry, _target _library _modules _definition _sources)
}
CONFIG(debug, debug|release): mode = debug
else: mode = release
integration.files = $$OUT_PWD/qwk-$${mode}.ini
!write_file($$integration.files, meta): error("Cannot generate $$integration.files")
INSTALLS += integration modules feature
!isEmpty(init.files): INSTALLS += init
