/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/qconstructormacros.h>
#include <QtCore/qtsymbolmacros.h>

// qmake places the qmldir and the QML sources in a single resource in the static archive.
QT_DECLARE_EXTERN_RESOURCE(qmake_QWindowKit);

static void retainQWKResources() {
    QT_KEEP_RESOURCE(qmake_QWindowKit);
}
Q_CONSTRUCTOR_FUNCTION(retainQWKResources)
