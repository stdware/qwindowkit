/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QPointer>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

#include <optional>

namespace QWK {

    /**
     * @brief Observer of the scene geometry of one item.
     *
     * The scene geometry of an item changes with the geometry and the transform of every item on
     * its chain of visual parents, which can differ from the QObject ownership. The tracker
     * observes the whole chain, coalesces the changes of one event loop iteration, and emits
     * changed() once. The class is platform independent, so that the geometry contract of the
     * native button area of macOS can be tested on every platform.
     */
    class QuickAreaTracker final : public QObject {
        Q_OBJECT
    public:
        explicit QuickAreaTracker(QQuickItem *item, QObject *parent = nullptr);
        ~QuickAreaTracker() override;

        /** @brief Returns the tracked item, or @c nullptr after its destruction. */
        [[nodiscard]] QQuickItem *item() const {
            return m_item;
        }

        /**
         * @brief Returns the bounding rectangle of the item in the coordinates of a window, with
         *        the edges rounded outwards to whole pixels.
         *
         * @return The rectangle, or an empty rectangle if the item is destroyed, invisible or
         *         belongs to another window.
         */
        [[nodiscard]] QRect sceneRect(const QWindow *hostWindow) const;

        [[nodiscard]] static std::optional<QRect> itemRect(const QQuickItem *item,
                                                           const QWindow *host);

    Q_SIGNALS:
        /**
         * @brief Emitted after the scene rectangle, the visibility, the window or the existence
         *        has changed.
         */
        void changed();

    private:
        void scheduleRefresh(bool rebuild = false);
        void rebuildConnections();
        void clearConnections();
        void refresh();
        [[nodiscard]] QRect mappedRect() const;

        QPointer<QQuickItem> m_item;
        QList<QMetaObject::Connection> m_connections;
        QRect m_lastRect;
        QQuickWindow *m_lastWindow = nullptr; // Used for identity only and never dereferenced.
        bool m_hadItem = false;
        bool m_pending = false;
        bool m_rebuild = true;

        Q_DISABLE_COPY_MOVE(QuickAreaTracker)
    };

}
