/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "chromeattachment_p.h"

#include <QtGui/qpa/qplatformwindow.h>

#include "backendregistry_p.h"
#include "drawnborder_p.h"
#include "platformbackend_p.h"
#include "windowchrome_p.h"
#include "windowchromewatcher_p.h"

namespace QWK {

    /** @brief Returns the native handle of a window, or 0 if its platform window does not exist. */
    [[nodiscard]] static WId platformWindowId(const QWindow *window) {
        if (!window)
            return 0;
        const auto platformWindow = window->handle();
        return platformWindow ? platformWindow->winId() : 0;
    }

    ChromeAttachment::ChromeAttachment(WindowChromePrivate *host) : m_owner(host) {
    }
    ChromeAttachment::~ChromeAttachment() = default;
    void ChromeAttachment::start() {
        m_watcher = std::make_unique<WindowChromeWatcher>(m_owner);
        m_owner->watchHost(m_watcher.get());
        sync();
    }

    void ChromeAttachment::shutdown() {
        if (m_shutdown)
            return;
        m_shutdown = true;
        if (m_backend)
            destroyBackend();
        else
            restoreHost();
        if (!m_owner->isHostBeingDestroyed()) {
            if (m_window)
                m_window->removeEventFilter(m_watcher.get());
            m_owner->host()->removeEventFilter(m_watcher.get());
        }
        m_window.clear();
        m_watcher.reset();
    }

    void ChromeAttachment::sync() {
        if (m_shutdown)
            return;
        if (!m_owner->settings().isEnabled() || m_surfaceAboutToBeDestroyed)
            m_watcher->setInputEnabled(false);
        if (m_syncing) {
            m_syncRequested = true;
            return;
        }
        auto q = m_owner->publicObject();
        const QPointer<WindowChrome> guard(q);
        m_syncing = true;
        do {
            m_syncRequested = false;
            setWindow(m_owner->hostWindow());

            if (!m_owner->settings().isEnabled()) {
                if (m_backend)
                    destroyBackend();
                if (!guard)
                    return;
                continue;
            }
            if (!m_backend) {
                createBackend();
                if (!guard)
                    return;
            }

            const WId winId = m_surfaceAboutToBeDestroyed ? 0 : platformWindowId(m_window);
            if (m_backend && m_backend->windowId() != winId) {
                m_watcher->setInputEnabled(false);
                if (m_backend->windowId()) {
                    m_backend->detach();
                    if (!guard)
                        return;
                }
                if (winId && m_backend && !m_syncRequested) {
                    m_backend->attach(winId);
                    if (!guard)
                        return;
                }
            }
            if (m_backend && m_backend->windowId() && !m_syncRequested && !m_shutdown &&
                m_owner->settings().isEnabled() && !m_surfaceAboutToBeDestroyed)
                m_watcher->setInputEnabled(true);
        } while (m_syncRequested && !m_shutdown);
        m_syncing = false;
        m_owner->buttons.updateMaximizeButton();
    }

    void ChromeAttachment::ensureRequiredFlags() {
        if (!m_backend || m_owner->isHostBeingDestroyed())
            return;
        const Qt::WindowFlags flags = m_owner->hostFlags();
        const Qt::WindowFlags missing = m_backend->requiredFlags() & ~flags;
        if (!missing)
            return;
        m_addedFlags |= missing;
        m_owner->setHostFlags(flags | missing);
    }

    void ChromeAttachment::surfaceChanged(bool destroying) {
        m_surfaceAboutToBeDestroyed = destroying;
        sync();
    }

    void ChromeAttachment::createBackend() {
        const auto &descriptor = BackendRegistry::select();
        m_backend.reset(descriptor.create({m_owner, descriptor}));
        m_addedFlags = {};
        const QPointer<WindowChrome> guard(m_owner->publicObject());
        ensureRequiredFlags();
        if (!guard)
            return;
        m_owner->backendCreated();
        if (!guard || m_backend->hasSystemBorder())
            return;
        auto border = m_owner->createDrawnBorder();
        if (guard && border) {
            m_drawnBorder = std::move(border);
            m_drawnBorder->start();
        }
    }

    void ChromeAttachment::destroyBackend() {
        auto q = m_owner->publicObject();
        const QPointer<WindowChrome> guard(q);
        m_watcher->setInputEnabled(false);
        m_drawnBorder.reset();
        if (!guard)
            return;
        m_owner->backendAboutToBeDestroyed();
        if (!guard)
            return;
        /*
         * The backend is removed from the member before it detaches, so that a reentrant sync()
         * during the detachment does not use it.
         */
        const std::unique_ptr<PlatformBackend> backend = std::move(m_backend);
        backend->detach();
        if (!guard)
            return;
        restoreHost();
        if (guard)
            m_owner->setActiveEffect(WindowChrome::NoEffect);
    }

    void ChromeAttachment::restoreHost() {
        // A detach callback can destroy the chrome after the backend has moved to a local owner.
        const QPointer<WindowChrome> guard(m_owner->publicObject());
        const Qt::WindowFlags added = std::exchange(m_addedFlags, {});
        if (added && !m_owner->isHostBeingDestroyed())
            m_owner->setHostFlags(m_owner->hostFlags() & ~added);
        if (guard)
            m_owner->restoreHostCursor();
    }

    void ChromeAttachment::setWindow(QWindow *window) {
        if (m_window == window)
            return;
        if (m_window) {
            m_window->removeEventFilter(m_watcher.get());
            QObject::disconnect(m_window, nullptr, m_watcher.get(), nullptr);
        }
        m_watcher->setInputEnabled(false);
        m_window = window;
        m_surfaceAboutToBeDestroyed = false;
        if (!m_window)
            return;
        m_window->installEventFilter(m_watcher.get());
        const auto update = [this] { m_owner->buttons.updateMaximizeButton(); };
        WindowChromePrivate::watchSizeConstraints(window, m_watcher.get(), update);
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        /*
         * A QWindow host regains the required flags at once after the application changes the
         * flags of a visible window. A widget host is excluded, because QWidget::setWindowFlags()
         * writes the flags of the QWindow while it reparents the widget and stores the flags of
         * the widget afterwards, and the show event of the host converges the flags once the
         * widget is shown again.
         */
        if (m_window == m_owner->host()) {
            QObject::connect(m_window, &QWindow::flagsChanged, m_watcher.get(),
                             [this] { ensureRequiredFlags(); });
            QObject::connect(window, &QWindow::flagsChanged, m_watcher.get(), update);
        }
#endif
    }

    void ChromeAttachment::observeMouseBeforeWindowFilters(QWindow *window) {
        m_watcher->observeMouseBeforeWindowFilters(window);
    }

    QObject *ChromeAttachment::windowEventFilter() const {
        return m_watcher.get();
    }

    WindowChrome::Role ChromeAttachment::mouseRole(const QMouseEvent *event) const {
        return m_watcher->mouseRole(event);
    }
    void ChromeAttachment::queueButtonClick(WindowChrome::Role role) {
        if (m_watcher)
            m_watcher->queueButtonClick(role);
    }

}
