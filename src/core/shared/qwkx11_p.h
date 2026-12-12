/*
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2025-2027 Wing-summer (wingsummer)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/qsystemdetection.h>
#include <QtCore/qtclasshelpermacros.h>
#include <QtCore/qtconfigmacros.h>
#include <QtGui/qtgui-config.h>

#if defined(Q_OS_LINUX)
#  include <QtGui/qguiapplication_platform.h>
#  if QT_CONFIG(xcb)
/** @brief Defined if the X11 backend is compiled. */
#    define QWK_HAS_X11_BACKEND
#  endif
#endif

#ifdef QWK_HAS_X11_BACKEND

/*
 * Xlib types with the definitions of <X11/Xlib.h>, declared here so that the header does not
 * require the Xlib development headers.
 */
using Atom = unsigned long;
using Bool = int;
using XID = unsigned long;
using Window = XID;

union _XEvent;
using XEvent = union _XEvent;

namespace QWK {
    namespace Private {
        /**
         * @brief Xlib functions resolved from @c libX11 at run time.
         *
         * The X11 backend requires every function, and QWindowKit falls back to the Qt backend if
         * isValid() returns @c false.
         */
        struct X11API final {
            X11API();
            Q_DISABLE_COPY_MOVE(X11API)

            /** @brief Signature of @c XInternAtom(). */
            using XInternAtomFn = Atom (*)(Display *, const char *, Bool);
            /** @brief Signature of @c XSendEvent(). */
            using XSendEventFn = int (*)(Display *, Window, Bool, long, XEvent *);
            /** @brief Signature of @c XFlush(). */
            using XFlushFn = int (*)(Display *);
            /** @brief Signature of @c XUngrabPointer(). */
            using XUngrabPointerFn = int (*)(Display *, unsigned long);
            /** @brief Signature of @c XDefaultRootWindow(). */
            using XDefaultRootWindowFn = Window (*)(Display *);

            /** @brief @c XInternAtom(), or null. */
            XInternAtomFn XInternAtom = nullptr;
            /** @brief @c XSendEvent(), or null. */
            XSendEventFn XSendEvent = nullptr;
            /** @brief @c XFlush(), or null. */
            XFlushFn XFlush = nullptr;
            /** @brief @c XUngrabPointer(), or null. */
            XUngrabPointerFn XUngrabPointer = nullptr;
            /** @brief @c XDefaultRootWindow(), or null. */
            XDefaultRootWindowFn XDefaultRootWindow = nullptr;

            /** @brief Returns whether every function was resolved. */
            [[nodiscard]] inline bool isValid() const {
                return XInternAtom && XSendEvent && XFlush && XUngrabPointer && XDefaultRootWindow;
            }
        };

        /** @brief Returns the native function table resolved on first use. */
        [[nodiscard]] const X11API &x11API();
    }
}
#endif // QWK_HAS_X11_BACKEND
