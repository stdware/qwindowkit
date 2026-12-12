/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QWKCore/windowchrome.h>
#include <QWKCore/private/qwkglobal_p.h>

#include <QtCore/QPoint>
#include <QtCore/QSize>
#include <QtCore/qt_windows.h>

namespace QWK {

    /** @brief Geometry and resize constraints in physical client coordinates. */
    struct Win32HitTest final {
        QPoint point;
        QSize size;
        bool fixedWidth;
        bool fixedHeight;

        /** @brief Returns the native caption button code, or HTNOWHERE for other roles. */
        [[nodiscard]] static constexpr int captionButton(WindowChrome::Role role) {
            switch (role) {
                case WindowChrome::WindowIcon:
                    return HTSYSMENU;
                case WindowChrome::Help:
                    return HTHELP;
                case WindowChrome::Minimize:
                    return HTREDUCE;
                case WindowChrome::Maximize:
                    return HTZOOM;
                case WindowChrome::Close:
                    return HTCLOSE;
                default:
                    return HTNOWHERE;
            }
        }

        /**
         * @brief Returns the button code required by Snap Layout, except in the two physical
         *        pixels of the top and side resize borders of a normal window.
         */
        [[nodiscard]] int buttonHit(int button, bool normal) const {
            if (!normal)
                return button;
            const int side = horizontal(2);
            const int top = point.y() < 2 ? HTTOP : HTNOWHERE;
            if (!side && !top)
                return button;
            // HTCLIENT keeps the controls of a fixed window hoverable and clickable.
            return fixedWidth && fixedHeight ? HTCLIENT : resizeHit(side, top, HTBORDER);
        }

        /** @brief Returns the hit in the transparent native frame outside the controls of Qt. */
        [[nodiscard]] int nativeFrameHit(int hit) const {
            if (hit == HTCAPTION)
                return hit;
            if (fixedWidth && fixedHeight)
                return HTBORDER;
            // HTCLIENT outside the client area would direct input to a nonexistent control.
            switch (hit) {
                case HTTOPLEFT:
                    return resizeHit(HTLEFT, HTTOP, HTBORDER);
                case HTTOPRIGHT:
                    return resizeHit(HTRIGHT, HTTOP, HTBORDER);
                case HTBOTTOMLEFT:
                    return resizeHit(HTLEFT, HTBOTTOM, HTBORDER);
                case HTBOTTOMRIGHT:
                    return resizeHit(HTRIGHT, HTBOTTOM, HTBORDER);
                case HTLEFT:
                case HTRIGHT:
                    return fixedWidth ? HTBORDER : hit;
                case HTTOP:
                case HTBOTTOM:
                    return fixedHeight ? HTBORDER : hit;
                default:
                    return hit;
            }
        }

        /** @brief Returns the client, caption or resize code for a point in the client area. */
        [[nodiscard]] int clientHit(WindowChrome::Role role, int frame, bool systemBorder,
                                    Qt::WindowStates states) const {
            if (states & Qt::WindowFullScreen)
                return HTCLIENT;
            const int interior = role == WindowChrome::Caption ? HTCAPTION : HTCLIENT;
            if ((states & Qt::WindowMaximized) || (fixedWidth && fixedHeight))
                return interior;
            const int side = horizontal(frame);
            if (systemBorder) {
                // Only the top strip belongs to the client. Preserve title bar input if blocked.
                return point.y() < frame && !fixedHeight && !(fixedWidth && side) ? HTTOP
                                                                                  : interior;
            }
            const int vertical = resizeEdge(point.y(), size.height(), frame, HTTOP, HTBOTTOM);
            return side || vertical ? resizeHit(side, vertical, HTCLIENT) : interior;
        }

    private:
        [[nodiscard]] int horizontal(int frame) const {
            return resizeEdge(point.x(), size.width(), frame, HTLEFT, HTRIGHT);
        }

        /** @brief Returns a corner, the remaining resizable edge, or the blocked result. */
        [[nodiscard]] int resizeHit(int side, int vertical, int blocked) const {
            if (fixedWidth)
                side = HTNOWHERE;
            if (fixedHeight)
                vertical = HTNOWHERE;
            if (!side)
                return vertical ? vertical : blocked;
            if (!vertical)
                return side;
            if (vertical == HTTOP)
                return side == HTLEFT ? HTTOPLEFT : HTTOPRIGHT;
            return side == HTLEFT ? HTBOTTOMLEFT : HTBOTTOMRIGHT;
        }
    };
}
