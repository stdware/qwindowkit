/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "platformbackend_p.h"

#include "qwkglobal_p.h"
#include "windowchrome_p.h"

namespace QWK {

    PlatformBackend::PlatformBackend(BackendContext context)
        : m_host(context.host), m_name(context.descriptor.displayName()),
          m_supportsFeature(context.descriptor.isFeatureSupported) {
    }

    /*
     * A derived destructor detaches the backend while its own members still exist, because
     * detached() of the derived class runs only then.
     */
    PlatformBackend::~PlatformBackend() = default;

    bool PlatformBackend::hasSystemBorder() const {
        return false;
    }

    qreal PlatformBackend::drawnBorderRadius() const {
        return 0;
    }

    void PlatformBackend::setDrawnBorderVisible([[maybe_unused]] bool visible) {
    }

    QWindow *PlatformBackend::window() const {
        return m_host->window();
    }

    Qt::WindowFlags PlatformBackend::requiredFlags() const {
        return {};
    }

    void PlatformBackend::attach(WId winId) {
        Q_ASSERT(winId);
        Q_ASSERT(!m_windowId);
        m_windowId = winId;
        ++m_generation;
        const auto isCurrent = attachmentGuard();
        attached();
        /*
         * A native callback during attached() can destroy the backend or replace the native
         * window, and the settings then belong to the next attachment.
         */
        if (!isCurrent())
            return;
        const ChromeSettings settings = m_host->settings();
        applySettings(settings, ChromeSettings::AllFields);
        if (!isCurrent())
            return;
        Q_EMIT windowIdChanged(winId);
    }

    void PlatformBackend::detach() {
        if (!m_windowId || m_detaching)
            return;
        const QPointer<PlatformBackend> self(this);
        /*
         * The window chrome holds the backend in a local owner while the backend detaches, and a
         * callback during detached() can destroy the window chrome together with its host
         * interface.
         */
        const QPointer<WindowChrome> chrome(m_host->publicObject());
        m_detaching = true;
        detached();
        if (!self) [[unlikely]]
            return;
        m_detaching = false;
        m_windowId = 0;
        ++m_generation;
        if (!chrome) [[unlikely]]
            return;
        setActiveEffect(WindowChrome::NoEffect);
        if (self)
            Q_EMIT windowIdChanged(0);
    }

    void PlatformBackend::applySettings(const ChromeSettings &settings,
                                        ChromeSettings::Fields fields) {
        if (!(fields & ChromeSettings::EffectField))
            return;
        const auto backendName = name();
        setActiveEffect(WindowChrome::NoEffect);
        if (settings.effect() != WindowChrome::NoEffect) {
            QWK_WARNING << "The backend" << backendName << "does not support the effect"
                        << settings.effect();
        }
    }

    void PlatformBackend::showSystemMenu([[maybe_unused]] const QPoint &globalPos) {
    }

    void PlatformBackend::attached() {
    }

    void PlatformBackend::detached() {
    }

    void PlatformBackend::setActiveEffect(WindowChrome::Effect effect) {
        m_host->setActiveEffect(effect);
    }

}
