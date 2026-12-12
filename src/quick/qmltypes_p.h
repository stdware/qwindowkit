/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtQml/qqmlregistration.h>

#include <QWKCore/windowchrome.h>
#include <QWKQuick/quickchrome.h>

/**
 * @brief Declaration of WindowChrome for the QML type registrar, so that QWKCore does not depend
 *        on Qt Qml.
 *
 * The registrar requires the base classes of a QML type, which provide the enumerations and the
 * properties of the type @c WindowChrome.
 */
struct WindowChromeForeign final {
    Q_GADGET
    QML_FOREIGN(QWK::WindowChrome)
    QML_ANONYMOUS
};

/** @brief Declaration of QuickChrome for the QML type registrar. */
struct QuickChromeForeign final {
    Q_GADGET
    QML_FOREIGN(QWK::QuickChrome)
    QML_ANONYMOUS
};
