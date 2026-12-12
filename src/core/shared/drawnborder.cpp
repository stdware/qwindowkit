/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "drawnborder_p.h"

#include <QtCore/QEvent>
#include <QtCore/QPointer>

#include "platformbackend_p.h"
#include "windowchrome_p.h"

namespace QWK {

    DrawnBorder::DrawnBorder(WindowChromePrivate *host) : m_host(host) {
    }

    DrawnBorder::~DrawnBorder() = default;

    QColor DrawnBorder::colorFor(const WindowChromePrivate &host) {
        const auto window = host.window();
        if (!host.backend() || host.backend()->hasSystemBorder() || !window ||
            host.settings().borderWidth() <= 0 ||
            (window->windowStates() & (Qt::WindowMaximized | Qt::WindowFullScreen))) {
            return {};
        }
        return host.settings().borderColor(window->isActive());
    }

    void DrawnBorder::start() {
        m_host->host()->installEventFilter(this);
        const auto chrome = m_host->publicObject();
        connect(chrome, &WindowChrome::borderColorChanged, this, &DrawnBorder::update);
        connect(chrome, &WindowChrome::inactiveBorderColorChanged, this, &DrawnBorder::update);
        connect(chrome, &WindowChrome::borderWidthChanged, this, &DrawnBorder::update);
        connect(chrome, &WindowChrome::windowCornerPreferenceChanged, this, &DrawnBorder::update);
        connect(m_host->backend(), &PlatformBackend::windowIdChanged, this, &DrawnBorder::update);
        update();
    }

    bool DrawnBorder::eventFilter([[maybe_unused]] QObject *object, QEvent *event) {
        if (event->type() == QEvent::DevicePixelRatioChange || event->type() == QEvent::Move)
            update();
        return false;
    }

    void DrawnBorder::update() {
        /*
         * A geometry notification can change a setting during render(). A nested render
         * previously applied the new color before the outer render restored the stale color.
         * Only the final pass may report visibility to the native backend.
         */
        if (m_updating) {
            m_updatePending = true;
            return;
        }
        const QPointer<DrawnBorder> self(this);
        m_updating = true;
        do {
            m_updatePending = false;
            const auto backend = m_host->backend();
            const auto color = colorFor(*m_host);
            const bool visible = render(color, m_host->settings().borderWidth(),
                                        color.isValid() ? backend->drawnBorderRadius() : 0);
            if (!self)
                return;
            if (!m_updatePending)
                backend->setDrawnBorderVisible(visible);
            if (!self)
                return;
        } while (m_updatePending);
        m_updating = false;
    }

}
