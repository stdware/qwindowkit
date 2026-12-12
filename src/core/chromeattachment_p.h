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

#include <QtCore/QPointer>
#include <QtGui/QMouseEvent>
#include <QtGui/QWindow>

#include <memory>

#include <QWKCore/windowchrome.h>

namespace QWK {

    class PlatformBackend;
    class DrawnBorder;
    class WindowChromeWatcher;

    /** @brief Native attachment and attachment-scoped input for a single host. */
    class QWK_CORE_EXPORT ChromeAttachment final {
    public:
        explicit ChromeAttachment(WindowChromePrivate *host);
        ~ChromeAttachment();
        void start();
        void shutdown();
        bool isShutdown() const {
            return m_shutdown;
        }
        bool surfaceClosing() const {
            return m_surfaceAboutToBeDestroyed;
        }
        /**
         * @brief Returns the object that is installed as event filter on the current window.
         *
         * A filter that forwards an event to the remaining filters of the window passes this
         * object to forwardObjectEventFilters().
         */
        [[nodiscard]] QObject *windowEventFilter() const;

        [[nodiscard]] WindowChrome::Role mouseRole(const QMouseEvent *event) const;

        /** @brief Queues a non-pointer click within the current attachment, if present. */
        void queueButtonClick(WindowChrome::Role role);

        /** @brief Routes mouse events of a fixed window host before its object filters. */
        void observeMouseBeforeWindowFilters(QWindow *window);

        /** @brief Returns the current window, or @c nullptr. */
        [[nodiscard]] QWindow *window() const {
            return m_window;
        }

        /** @brief Returns the backend, or @c nullptr if the window chrome is disabled. */
        [[nodiscard]] PlatformBackend *backend() const {
            return m_backend.get();
        }
        /**
         * @brief Derives the window, the native handle and the backend from the host and the
         *        settings, and converges to them.
         *
         * A call during another call of sync() is executed when the outer call completes, because
         * a native callback can request a new state while the previous one is applied.
         */
        void sync();

    private:
        friend class WindowChromeWatcher;
        /** @brief Adds the required window flags that the host lacks, before the window shows. */
        void ensureRequiredFlags();
        /**
         * @brief Synchronizes the native attachment after a surface transition.
         *
         * sync() treats the native window as absent while the flag is set, therefore the backend
         * detaches while the native window still exists.
         */
        void surfaceChanged(bool destroying);

        WindowChromePrivate *const m_owner;
        void createBackend();
        void destroyBackend();
        void restoreHost();
        void setWindow(QWindow *window);
        QPointer<QWindow> m_window;
        std::unique_ptr<WindowChromeWatcher> m_watcher;
        std::unique_ptr<PlatformBackend> m_backend;
        std::unique_ptr<DrawnBorder> m_drawnBorder;

        /** @brief Window flags that the window chrome added to the host and removes again. */
        Qt::WindowFlags m_addedFlags;

        bool m_surfaceAboutToBeDestroyed = false;
        bool m_syncing = false;
        bool m_syncRequested = false;
        bool m_shutdown = false;

        Q_DISABLE_COPY_MOVE(ChromeAttachment)
    };

}
