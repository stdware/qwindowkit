/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtGui/QWindow>
#include <QtGui/qtestsupport_gui.h>
#ifdef QT_WIDGETS_LIB
#  include <QtWidgets/qtestsupport_widgets.h>
#endif

#ifdef Q_OS_WINDOWS
#  include <QtCore/qt_windows.h>
#endif

namespace QwkTest {

    /** @brief Shows a widget or window and returns whether Qt reports exposure. */
    template <class Window, class... Timeout>
    [[nodiscard]] bool showAndWait(Window *window, Timeout... timeout) {
        window->show();
        return QTest::qWaitForWindowExposed(window, timeout...);
    }

    /**
     * @brief Returns whether a shown window becomes exposed.
     *
     * CTest can launch with STARTUPINFO requesting that the first window stay hidden.
     * A second explicit show makes exposure deterministic without requiring activation.
     */
    [[nodiscard]] inline bool waitForExposure(QWindow *window) {
#ifdef Q_OS_WINDOWS
        ::ShowWindow(reinterpret_cast<HWND>(window->winId()), SW_SHOWNOACTIVATE);
#endif
        return QTest::qWaitForWindowExposed(window);
    }

}
