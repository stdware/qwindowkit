/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QCoreApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QWindow>

namespace QwkTest {

    /** @brief Sends a left-button drag event at the specified global position. */
    inline void sendDragEvent(QWindow *window, QEvent::Type type, const QPoint &global) {
        const Qt::MouseButtons buttons =
            type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton;
        const Qt::MouseButton button = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
        QMouseEvent event(type, QPointF(5, 5), QPointF(5, 5), QPointF(global), button, buttons,
                          Qt::NoModifier);
        QCoreApplication::sendEvent(window, &event);
    }

}
