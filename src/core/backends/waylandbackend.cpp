/*
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2025-2027 Wing-summer (wingsummer)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "waylandbackend_p.h"

#include "qwkglobal_p.h"
#include "backendregistry_p.h"

#ifdef QWK_HAS_WAYLAND_BACKEND
#  include <QtGui/QGuiApplication>
#  include <QtGui/private/qhighdpiscaling_p.h>
#  include <QtGui/qpa/qplatformnativeinterface.h>

namespace QWK {
    static inline void xdg_toplevel_show_window_menu(struct xdg_toplevel *xdg_toplevel,
                                                     struct wl_seat *seat, uint32_t serial,
                                                     int32_t x, int32_t y) {
        constexpr auto XDG_TOPLEVEL_SHOW_WINDOW_MENU = 4;
        const auto &api = QWK::Private::waylandAPI();
        Q_ASSERT(api.isValid());
        api.wl_proxy_marshal_flags(
            reinterpret_cast<struct wl_proxy *>(xdg_toplevel), XDG_TOPLEVEL_SHOW_WINDOW_MENU,
            nullptr, api.wl_proxy_get_version(reinterpret_cast<struct wl_proxy *>(xdg_toplevel)), 0,
            seat, serial, x, y);
    }

    WaylandBackend::~WaylandBackend() = default;

    void WaylandBackend::showSystemMenu(const QPoint &globalPos) {
        const auto window = this->window();
        if (!windowId() || !window) {
            QWK_DEBUG << "Wayland window menu request skipped. The window has no native surface.";
            return;
        }
        auto *waylandApp = qApp->nativeInterface<QNativeInterface::QWaylandApplication>();
        if (!waylandApp) {
            QWK_DEBUG
                << "Wayland window menu request skipped. The Qt Wayland interface is unavailable.";
            return;
        }
        uint serial = waylandApp->lastInputSerial();
        wl_seat *seat = waylandApp->lastInputSeat();
        if (serial == 0 || !seat) {
            QWK_DEBUG
                << "Wayland window menu request skipped. The input serial or seat is missing.";
            return;
        }

        auto *nativeInterface = QGuiApplication::platformNativeInterface();
        if (!nativeInterface) {
            QWK_DEBUG << "Wayland window menu request skipped. The platform native interface is "
                         "unavailable.";
            return;
        }
        auto toplevel = static_cast<xdg_toplevel *>(
            nativeInterface->nativeResourceForWindow("xdg_toplevel", window));
        if (!toplevel) {
            QWK_DEBUG << "Wayland window menu request skipped. The window has no xdg_toplevel.";
            return;
        }
        const QPointF localPos = window->mapFromGlobal(QPointF(globalPos));
        /*
         * QtBackend sets Qt::FramelessWindowHint, therefore the content origin and the
         * surface origin coincide. The scale factor of Qt is removed, and the buffer scale of
         * Wayland is not applied.
         */
        const QPoint surfacePos = QHighDpi::toNativeLocalPosition(localPos, window).toPoint();
        xdg_toplevel_show_window_menu(toplevel, seat, serial, surfacePos.x(), surfacePos.y());

        wl_display *d = waylandApp->display();
        if (d) {
            const auto &api = QWK::Private::waylandAPI();
            Q_ASSERT(api.isValid());
            if (api.wl_display_flush(d) < 0)
                QWK_DEBUG << "The Wayland window menu request could not be flushed immediately.";
        }
    }

    const BackendDescriptor waylandBackendDescriptor =
        makeMenuBackendDescriptor<WaylandBackend, Private::waylandAPI>("wayland");

}
#else
namespace QWK {
    const BackendDescriptor waylandBackendDescriptor = unavailableQtBackend("wayland");
}
#endif // QWK_HAS_WAYLAND_BACKEND
