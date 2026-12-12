/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

// Qt 6.9 qyieldcpu.h requires the ARM intrinsic declaration in non-system headers.
#if defined(__APPLE__) && defined(__aarch64__) && defined(__clang__)
#  include <arm_acle.h>
#endif

#include <QtCore/qtsymbolmacros.h>

#include <QWKQuick/quickchrome.h>

/*
 * The linker can omit the host resolver if an application references only QWKCore.
 * The consuming binary retains the module entry points, including in static builds.
 */
static void retainQWKQuick() {
    QT_KEEP_SYMBOL_HELPER(QWK::QuickChrome::of, hostResolver);
    QT_KEEP_SYMBOL_HELPER(QWK::registerQmlTypes, registration);
}
Q_CONSTRUCTOR_FUNCTION(retainQWKQuick)
