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
#  if QT_CONFIG(wayland)
/** @brief Defined if the Wayland backend is compiled. */
#    define QWK_HAS_WAYLAND_BACKEND
#  endif
#endif

#ifdef QWK_HAS_WAYLAND_BACKEND
#  include <cstdint>

/*
 * Opaque types of the Wayland client library, declared here so that the header does not require
 * the Wayland development headers.
 */
struct wl_display;
struct wl_interface;
struct wl_proxy;

namespace QWK {
    namespace Private {
        /**
         * @brief Functions of @c libwayland-client resolved at run time.
         *
         * The Wayland backend requires every function, and QWindowKit falls back to the Qt
         * backend if isValid() returns @c false.
         */
        struct WaylandAPI final {
            WaylandAPI();
            Q_DISABLE_COPY_MOVE(WaylandAPI)

            /** @brief Signature of @c wl_display_flush(). */
            using wl_display_flush_fn = int (*)(::wl_display *);
            /** @brief Signature of @c wl_proxy_marshal_flags(). */
            using wl_proxy_marshal_flags_fn = ::wl_proxy *(*)(::wl_proxy *, std::uint32_t,
                                                              const ::wl_interface *, std::uint32_t,
                                                              std::uint32_t, ...);
            /** @brief Signature of @c wl_proxy_get_version(). */
            using wl_proxy_get_version_fn = std::uint32_t (*)(::wl_proxy *);

            /** @brief @c wl_display_flush(), or null. */
            wl_display_flush_fn wl_display_flush = nullptr;
            /** @brief @c wl_proxy_marshal_flags(), or null. */
            wl_proxy_marshal_flags_fn wl_proxy_marshal_flags = nullptr;
            /** @brief @c wl_proxy_get_version(), or null. */
            wl_proxy_get_version_fn wl_proxy_get_version = nullptr;

            /** @brief Returns whether every function was resolved. */
            [[nodiscard]] inline bool isValid() const {
                return wl_display_flush && wl_proxy_marshal_flags && wl_proxy_get_version;
            }
        };

        /** @brief Returns the native function table resolved on first use. */
        [[nodiscard]] const WaylandAPI &waylandAPI();
    }
}
#endif // QWK_HAS_WAYLAND_BACKEND
