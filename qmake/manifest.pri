# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

QWK_INPUT = $$QWK_ROOT/src/modules.json
QMAKE_INTERNAL_INCLUDED_FILES += $$QWK_INPUT
json = $$cat($$QWK_INPUT, blob)
!parseJson(json, manifest): error("Cannot load $$QWK_INPUT")
!versionAtLeast(QT_VERSION, $$manifest.qtMinimum): error("QWindowKit requires Qt $$manifest.qtMinimum or later.")

# Returns whether a module or feature is enabled after its CONFIG toggle.
defineTest(qwkEnabled) {
    enabled = $$eval(manifest.$${1}.default)
    toggle = $$eval(manifest.$${1}.qmakeToggle)
    contains(CONFIG, $$toggle):equals(enabled, false): return(true)
    !contains(CONFIG, $$toggle):equals(enabled, true): return(true)
    return(false)
}

defineReplace(qwkList) {
    path = manifest.$$1
    !isEmpty(2): path = $${path}.$$2
    keys = $$eval($${path}._KEYS_)
    values =
    for(key, keys): values += $$eval($${path}.$${key})
    return($$values)
}

# Returns a module and its bases in static link order.
defineReplace(qwkHierarchy) {
    chain = $$1
    current = $$1
    for(ever) {
        current = $$eval(manifest.$${current}.base)
        isEmpty(current): break()
        contains(chain, $$current): error("Cyclic module dependency at $$current")
        !contains(QWK_MODULES, $$current): error("QWindowKit module $$1 requires $$current")
        chain += $$current
    }
    return($$chain)
}

# Returns inherited Qt modules in dependency order.
defineReplace(qwkQtModules) {
    chain = $$qwkHierarchy($$1)
    result =
    for(item, chain): result = $$qwkList($$item, $$2) $$result
    return($$unique(result))
}

# Appends C++ sources and headers from a manifest list.
defineTest(qwkAddSources) {
    for(file, 1) {
        contains(file, .*\\.h$): HEADERS += $$file
        else: SOURCES += $$file
    }
    export(HEADERS)
    export(SOURCES)
    return(true)
}
