/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QHash>
#include <QtCore/QPointer>

#include "quickchromeattached_p.h"

namespace QWK {

    /** @brief Pending property and handler assignments for an unbound target. */
    struct QuickPendingProperties final {
        ChromeSettings values;
        ChromeSettings::Fields fields;
        QHash<WindowChrome::Role, QJSValue> handlers;

        [[nodiscard]] bool empty() const {
            return !fields && handlers.isEmpty();
        }

        template <class Current>
        void apply(QuickChrome *chrome, QuickChromeAttached *source, const Current &current);
    };

    /** @brief Window association and signal connections of an attached object. */
    class QuickChromeBinding final {
    public:
        explicit QuickChromeBinding(QuickChromeAttachedPrivate *owner);
        ~QuickChromeBinding();
        void updateWindow();
        void ensureChrome();
        [[nodiscard]] QuickChrome *chrome() const {
            return m_chrome;
        }

    private:
        friend class QuickChromeAttachedPrivate;
        void leaveWindow();
        void disconnectChrome();
        void connectChrome(QuickChrome *chrome);
        void chromeDestroyed();
        [[nodiscard]] QQuickWindow *targetWindow() const;
        QuickChromeAttachedPrivate *const m_owner;
        QPointer<QuickChrome> m_chrome;
        QPointer<QQuickWindow> m_window;
        QList<QMetaObject::Connection> m_chromeConnections;
        quint64 revision = 0;
        Q_DISABLE_COPY_MOVE(QuickChromeBinding)
    };

    /** @brief Private implementation of the QML attached object. */
    class QuickChromeAttachedPrivate final {
        Q_DECLARE_PUBLIC(QuickChromeAttached)
    public:
        QuickChromeAttachedPrivate(QuickChromeAttached *q, QObject *target);
        ~QuickChromeAttachedPrivate();

        /** @brief Connects existing attached objects after QuickChrome::of() creates a chrome. */
        static void chromeCreated(QuickChrome *chrome);

        /** @brief Applies a write or reset to the window chrome or the pending settings. */
        template <class Write>
        void writeProperty(ChromeSettings::Field field, void (QuickChromeAttached::*signal)(),
                           void (ChromeSettings::*reset)(), Write write);

        /** @brief Emits the change signals of all window properties. */
        void emitWindowPropertiesChanged();

        QuickChromeAttached *const q_ptr;
        QObject *const target;
        QPointer<QQuickItem> item;
        WindowChrome::Role role = WindowChrome::NoRole;
        QuickPendingProperties pending;
        // Unregister the item before destruction of the attached state.
        QuickChromeBinding binding{this};

    private:
        Q_DISABLE_COPY_MOVE(QuickChromeAttachedPrivate)
    };

}
