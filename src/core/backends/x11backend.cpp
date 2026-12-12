/*
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2025-2027 Wing-summer (wingsummer)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "x11backend_p.h"

#include "qwkglobal_p.h"
#include "backendregistry_p.h"

#ifdef QWK_HAS_X11_BACKEND

#  include <QtGui/QGuiApplication>
#  include <QtGui/private/qhighdpiscaling_p.h>

// Layout of the Xlib client message. Display remains an opaque type.
typedef struct {
    int type;
    unsigned long serial; // Serial number of the last request that the server processed
    Bool send_event;      // Whether a SendEvent request sent the event
    Display *display;     // Display from which the event was read
    Window window;
    Atom message_type;
    int format;
    union {
        char b[20];
        short s[10];
        long l[5];
    } data;
} XClientMessageEvent;

// Xlib uses the union to give every event the same size.
union _XEvent {
    // The other members are omitted, and the padding keeps the size of the union.
    XClientMessageEvent xclient;
    long pad[24];
};

namespace QWK {

    X11Backend::~X11Backend() = default;

    void X11Backend::showSystemMenu(const QPoint &pos) {
        const auto window = this->window();
        if (!windowId() || !window) {
            QWK_DEBUG << "X11 window menu request skipped. The window has no XID.";
            return;
        }

        auto *x11app = qApp->nativeInterface<QNativeInterface::QX11Application>();
        if (!x11app) {
            QWK_DEBUG << "X11 window menu request skipped. The Qt X11 interface is unavailable.";
            return;
        }

        auto display = x11app->display();
        if (!display) {
            QWK_DEBUG << "X11 window menu request skipped. The X11 display is unavailable.";
            return;
        }

        const auto &api = QWK::Private::x11API();
        Q_ASSERT(api.isValid());

        // X11 macros as constexpr constants
        constexpr auto None = 0L;
        constexpr auto ClientMessage = 33;
        constexpr auto False = 0;
        constexpr auto True = 1;
        constexpr auto Button3 = 3;
        constexpr auto SubstructureNotifyMask = 1L << 19;
        constexpr auto SubstructureRedirectMask = 1L << 20;

        // The window is identified by its XID.
        auto xwin = static_cast<Window>(windowId());
        /*
         * A window manager that supports the message has interned the atom. The lookup therefore
         * creates no atom, so that a window manager without support receives no message. An
         * earlier implementation created the atom, which made the check ineffective.
         */
        Atom atom = api.XInternAtom(display, "_GTK_SHOW_WINDOW_MENU", True);
        if (atom == None) {
            QWK_DEBUG
                << "X11 window menu request skipped. The _GTK_SHOW_WINDOW_MENU atom is absent.";
            return;
        }
        XEvent ev = {};
        ev.xclient.type = ClientMessage;
        ev.xclient.window = xwin;
        ev.xclient.message_type = atom;

        /*
         * The format member is 8, 16 or 32 and specifies whether the data is a list of bytes,
         * shorts or longs.
         */
        ev.xclient.format = 32;

        /*
         * The root coordinates are native. The scaling of Qt keeps the origin of each screen and
         * scales the offset inside the screen. An earlier implementation multiplied the position
         * by the device pixel ratio, which misplaced the menu on every screen that is not at the
         * origin.
         */
        const QPoint rootPos = QHighDpi::toNativeGlobalPosition(QPointF(pos), window).toPoint();
        ev.xclient.data.l[0] = Button3; // Right button
        ev.xclient.data.l[1] = rootPos.x();
        ev.xclient.data.l[2] = rootPos.y();

        Window root = api.XDefaultRootWindow(display);
        api.XUngrabPointer(display, 0L);
        if (!api.XSendEvent(display, root, False, SubstructureRedirectMask | SubstructureNotifyMask,
                            &ev))
            QWK_DEBUG << "XSendEvent failed for the X11 window menu.";
        api.XFlush(display);
    }

    const BackendDescriptor x11BackendDescriptor =
        makeMenuBackendDescriptor<X11Backend, Private::x11API>("x11");

}
#else
namespace QWK {
    const BackendDescriptor x11BackendDescriptor = unavailableQtBackend("x11");
}
#endif // QWK_HAS_X11_BACKEND
