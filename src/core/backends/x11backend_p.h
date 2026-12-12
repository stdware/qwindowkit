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

#include <QWKCore/private/qtbackend_p.h>
#include <QWKCore/private/qwkx11_p.h>

#ifdef QWK_HAS_X11_BACKEND

namespace QWK {

    /**
     * @brief Backend of the @c xcb platform plugin.
     *
     * The backend extends the Qt backend with the window menu of the window manager, which it
     * requests with the client message @c _GTK_SHOW_WINDOW_MENU.
     */
    class X11Backend final : public QtBackend {
        Q_OBJECT
    public:
        static constexpr QStringView pluginPrefix = u"xcb";

        using QtBackend::QtBackend;
        ~X11Backend() override;

        void showSystemMenu(const QPoint &globalPos) override;

    private:
        Q_DISABLE_COPY_MOVE(X11Backend)
    };

}

#endif // QWK_HAS_X11_BACKEND
