/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtGui/QWindow>

#include <AppKit/AppKit.h>

namespace QwkTest {

    /** @brief Returns the native view of a widget or window. */
    template <class Window>
    [[nodiscard]] NSView *viewOf(Window *window) {
        return reinterpret_cast<NSView *>(window->winId());
    }

    /** @brief Returns the containing window of the native view, or nil if detached. */
    template <class Window>
    [[nodiscard]] NSWindow *nsWindow(Window *window) {
        return [viewOf(window) window];
    }

}
