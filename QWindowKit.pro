# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

TEMPLATE = subdirs
include(qmake/config.pri)

for(module, QWK_MODULES) {
    name = $$lower($$module)
    $${name}.subdir = src/$$name
    base = $$eval(manifest.$${module}.base)
    !isEmpty(base): $${name}.depends = $$lower($$base)
    SUBDIRS += $$name
    qwk_examples:!isEmpty(base) {
        example = $$eval(manifest.$${module}.example)
        $${example}.subdir = examples/$$example
        $${example}.depends = $$name
        SUBDIRS += $$example
    }
}
qwk_designer {
    designer.subdir = src/designer
    !contains(QWK_MODULES, $$manifest.Designer.base): error("Designer requires $$manifest.Designer.base")
    designer.depends = $$lower($$manifest.Designer.base)
    SUBDIRS += designer
}
