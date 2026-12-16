# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

QWK_MODULE = Core
include(../../qmake/library.pri)
INCLUDEPATH += backends kernel shared
contains(QWK_MODULES, Quick): CONFIG += metatypes

configHeader = "$${LITERAL_HASH}pragma once"
for(index, manifest.features._KEYS_) {
    name = $$eval(manifest.features.$${index}.name)
    value = -1
    qwkEnabled(features.$$index): value = 1
    configHeader += "$${LITERAL_HASH}define $$name $$value"
}
!write_file($$headerDir/qwkconfig.h, configHeader): error("Cannot generate qwkconfig.h")
publicHeaders.files += $$headerDir/qwkconfig.h
include(../../qmake/install.pri)
