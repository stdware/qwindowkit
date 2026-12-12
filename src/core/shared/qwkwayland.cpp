/*
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2025-2027 Wing-summer (wingsummer)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "qwkwayland_p.h"

#ifdef QWK_HAS_WAYLAND_BACKEND
#  include <QtCore/QLibrary>

using namespace Qt::StringLiterals;

namespace QWK {
    namespace Private {

        WaylandAPI::WaylandAPI() {
            QLibrary waylib(u"libwayland-client.so"_s);
            bool loaded = false;
            if (waylib.load()) {
                loaded = true;
            } else {
                waylib.setFileName(u"libwayland-client.so.0"_s);
                if (waylib.load()) {
                    loaded = true;
                }
            }

            if (loaded) {
                wl_display_flush = reinterpret_cast<WaylandAPI::wl_display_flush_fn>(
                    waylib.resolve("wl_display_flush"));
                wl_proxy_marshal_flags = reinterpret_cast<WaylandAPI::wl_proxy_marshal_flags_fn>(
                    waylib.resolve("wl_proxy_marshal_flags"));
                wl_proxy_get_version = reinterpret_cast<WaylandAPI::wl_proxy_get_version_fn>(
                    waylib.resolve("wl_proxy_get_version"));
            }
        }

        const WaylandAPI &waylandAPI() {
            static const WaylandAPI functions;
            return functions;
        }

    }
}
#endif // QWK_HAS_WAYLAND_BACKEND
