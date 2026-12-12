/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickareatracker_p.h"

#include <QtCore/QTimer>

namespace QWK {

    QuickAreaTracker::QuickAreaTracker(QQuickItem *item, QObject *parent)
        : QObject(parent), m_item(item) {
        rebuildConnections();
        m_lastRect = mappedRect();
        m_lastWindow = item ? item->window() : nullptr;
        m_hadItem = item != nullptr;
    }

    QuickAreaTracker::~QuickAreaTracker() {
        clearConnections();
    }

    std::optional<QRect> QuickAreaTracker::itemRect(const QQuickItem *item, const QWindow *host) {
        if (!host || !item || !item->isVisible() || item->window() != host)
            return std::nullopt;
        const auto transform = item->itemTransform(nullptr, nullptr);
        if (item->size().isEmpty() || !transform.isInvertible())
            return std::nullopt;
        const auto bounds = transform.mapRect(QRectF(QPointF(), item->size()));
        if (bounds.isEmpty() || !qIsFinite(bounds.left()) || !qIsFinite(bounds.right()) ||
            !qIsFinite(bounds.top()) || !qIsFinite(bounds.bottom()))
            return std::nullopt;
        return bounds.toAlignedRect();
    }
    QRect QuickAreaTracker::mappedRect() const {
        return sceneRect(m_item ? m_item->window() : nullptr);
    }
    QRect QuickAreaTracker::sceneRect(const QWindow *hostWindow) const {
        /*
         * Coordinates of an unrelated window are never interpreted as host coordinates. The
         * callback remains installed while the area is detached and becomes usable again after
         * reattachment.
         */
        return itemRect(m_item, hostWindow).value_or(QRect());
    }

    void QuickAreaTracker::clearConnections() {
        for (const auto &connection : std::as_const(m_connections))
            disconnect(connection);
        m_connections.clear();
    }

    void QuickAreaTracker::rebuildConnections() {
        clearConnections();
        m_rebuild = false;
        for (auto item = m_item.data(); item; item = item->parentItem()) {
            const auto geometryChanged = [this] { scheduleRefresh(); };
            m_connections.append(connect(item, &QQuickItem::xChanged, this, geometryChanged));
            m_connections.append(connect(item, &QQuickItem::yChanged, this, geometryChanged));
            m_connections.append(connect(item, &QQuickItem::widthChanged, this, geometryChanged));
            m_connections.append(connect(item, &QQuickItem::heightChanged, this, geometryChanged));
            m_connections.append(connect(item, &QQuickItem::scaleChanged, this, geometryChanged));
            m_connections.append(
                connect(item, &QQuickItem::rotationChanged, this, geometryChanged));
            m_connections.append(
                connect(item, &QQuickItem::transformOriginChanged, this, geometryChanged));
            m_connections.append(connect(item, &QQuickItem::visibleChanged, this, geometryChanged));
            const auto hierarchyChanged = [this] { scheduleRefresh(true); };
            m_connections.append(connect(item, &QQuickItem::parentChanged, this, hierarchyChanged));
            m_connections.append(connect(item, &QQuickItem::windowChanged, this, hierarchyChanged));
            // The traversal is deferred until the destruction or the reparenting has finished.
            m_connections.append(connect(item, &QObject::destroyed, this, hierarchyChanged));
        }
        if (m_item && m_item->window()) {
            /*
             * Qt provides no signal for changes of the transform list. The frame boundary on the
             * GUI thread also detects updates, additions and removals of QQuickTransform objects,
             * without polling an idle window and without reading items on the render thread.
             */
            m_connections.append(connect(m_item->window(), &QQuickWindow::afterAnimating, this,
                                         &QuickAreaTracker::refresh));
        }
    }

    void QuickAreaTracker::scheduleRefresh(bool rebuild) {
        m_rebuild |= rebuild;
        if (m_pending)
            return;
        m_pending = true;
        QTimer::singleShot(0, this, [this] {
            m_pending = false;
            refresh();
        });
    }

    void QuickAreaTracker::refresh() {
        if (m_rebuild)
            rebuildConnections();
        const QRect rect = mappedRect();
        auto window = m_item ? m_item->window() : nullptr;
        const bool hasItem = !m_item.isNull();
        if (rect == m_lastRect && window == m_lastWindow && hasItem == m_hadItem)
            return;
        m_lastRect = rect;
        m_lastWindow = window;
        m_hadItem = hasItem;
        /*
         * The state is committed before the notification. A receiver can reparent the item or
         * destroy the registration, therefore no member is accessed after the signal.
         */
        Q_EMIT changed();
    }

}
