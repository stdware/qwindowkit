/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickhittest_p.h"
#include <QtQuick/private/qquickitem_p.h>
#include <QtQuick/private/qquickmousearea_p.h>
#include <QtQuick/private/qquickpointerdevicehandler_p.h>

#include "quickchromeattached_p.h"
#include <QWKCore/private/titlebarbutton_p.h>
#include <QWKCore/private/windowchrome_p.h>
namespace QWK {
    /**
     * @brief Maps a scene point to the coordinates of an item through the inverse of its full
     *        transform, including all ancestors.
     *
     * @return The point in item coordinates, or no value if the transform is not invertible, as
     *         for an item with scale 0, which has no hit area. The scene bounding rectangle of a
     *         rotated item also contains empty corners, therefore the point is mapped instead of
     *         compared with that rectangle.
     */
    [[nodiscard]] static std::optional<QPointF> mapFromScene(const QQuickItem *item,
                                                             const QPointF &pos) {
        bool invertible = false;
        const QTransform sceneToItem = item->itemTransform(nullptr, nullptr).inverted(&invertible);
        if (!invertible)
            return std::nullopt;
        return sceneToItem.map(pos);
    }

    /**
     * @brief Returns whether a clipping item passes a point in its own coordinates on to its
     *        children, as the input delivery of Qt Quick decides.
     *
     * The delivery tests the bounds of a clipping item, not QQuickItem::contains(), therefore the
     * containment mask of the clipping item does not limit its children. Qt 6.11 and later use
     * the rectangle of the item enlarged by the largest margin of its pointer handlers, and
     * earlier versions use QQuickItem::clipRect(), which intersects the rectangle with the
     * viewport if the item has QQuickItem::ItemObservesViewport.
     */
    [[nodiscard]] static bool clipBoundsContain(const QQuickItem *item, const QPointF &localPos) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)
        return QQuickItemPrivate::get(item)->eventHandlingBounds().contains(localPos);
#else
        return item->clipRect().contains(localPos);
#endif
    }

    /**
     * @brief Returns whether a left press can reach the item or a pointer handler at the point.
     *
     * The aggregate accepted buttons can include disabled handlers. The item and the handlers
     * therefore require separate checks if the item has handlers.
     */
    [[nodiscard]] static bool acceptsPress(QQuickItem *item, const QPointF &pos) {
        const QPointer<QQuickItem> guard(item);
        const auto &extra = QQuickItemPrivate::get(item)->extra;
        const bool hasHandlers = extra.isAllocated() && !extra->pointerHandlers.isEmpty();
        const auto buttons =
            hasHandlers ? extra->acceptedMouseButtonsWithoutHandlers : item->acceptedMouseButtons();
        if (buttons.testFlag(Qt::LeftButton) && item->contains(pos) && guard) {
            /*
             * A closed Drawer keeps the Controls overlay visible for edge gestures. With no
             * popup children the overlay forwards ordinary presses to the content below it.
             * Its AllButtons mask previously obscured the entire title bar. Controls is an
             * optional QML import, so the library has no link dependency on Quick Templates.
             */
            const bool emptyOverlay =
                item->inherits("QQuickOverlay") && item->childItems().isEmpty();
            // MouseArea overrides the QML enabled property independently of QQuickItem.
            const auto area = qobject_cast<QQuickMouseArea *>(item);
            if (!emptyOverlay && (!area || area->isEnabled()))
                return true;
        }
        if (!guard || !hasHandlers)
            return false;
        bool checkContains = false;
        for (const auto handler : std::as_const(extra->pointerHandlers)) {
            const auto device = qobject_cast<QQuickPointerDeviceHandler *>(handler);
            if (!device || !device->enabled() ||
                !device->acceptedButtons().testFlag(Qt::LeftButton) ||
                !device->acceptedDevices().testFlag(QInputDevice::DeviceType::Mouse) ||
                !device->acceptedPointerTypes().testFlag(QPointingDevice::PointerType::Generic))
                continue;
            const qreal margin = device->margin();
            if (margin > 0) {
                if (item->boundingRect().adjusted(-margin, -margin, margin, margin).contains(pos))
                    return true;
            } else {
                // A containment mask can mutate the handler list. Invoke it only after iteration.
                checkContains = true;
            }
        }
        return checkContains && item->contains(pos) && guard;
    }

    /**
     * @brief Returns the frontmost role or mouse receiver in a branch, or NoRole on a miss.
     *
     * The former search among registered roles ignored an accepting MouseArea above Close.
     * Both the native hit test and automatic activation now follow the visual tree. A mouse
     * receiver inside a system button implements that button. An unrelated receiver blocks it.
     * Negative z children are painted behind their parent.
     */
    [[nodiscard]] static WindowChrome::Role hitBranch(QQuickItem *item, const QPointF &pos,
                                                      WindowChrome::Role inherited) {
        const auto d = QQuickItemPrivate::get(item);
        if (!item->isVisible() || !item->isEnabled() || d->culled)
            return WindowChrome::NoRole;
        const auto local = mapFromScene(item, pos);
        if (!local)
            return WindowChrome::NoRole;
        const QPointer<QQuickItem> guard(item);
        auto role = QuickChrome::role(item);
        if (!WindowChromePrivate::isHitTestRole(role) || !item->contains(*local))
            role = WindowChrome::NoRole;
        if (!guard) [[unlikely]]
            return WindowChrome::Interactive;
        if (role != WindowChrome::NoRole) {
            const auto area = qobject_cast<QQuickMouseArea *>(item);
            if (area && !area->isEnabled())
                role = WindowChrome::NoRole;
        }
        const auto branchRole = role == WindowChrome::NoRole ? inherited : role;
        const auto children = item->clip() && !clipBoundsContain(item, *local)
                                  ? QList<QQuickItem *>()
                                  : d->paintOrderChildItems();
        // A containment mask can remove a sibling. A shared snapshot detects any change
        // to the child list before another pointer from the paint order is used.
        const auto snapshot = item->childItems();
        const auto changed = [&] {
            return !guard || snapshot.constData() != item->childItems().constData();
        };
        // Visit the parent once, between the foreground and background children.
        const auto hitParent = [&] {
            if (role != WindowChrome::NoRole)
                return role;
            if (acceptsPress(item, *local))
                return TitleBarButton::find(inherited) ? inherited : WindowChrome::Interactive;
            return changed() ? WindowChrome::Interactive : WindowChrome::NoRole;
        };
        bool parentVisited = false;
        for (auto child = children.crbegin(); child != children.crend(); ++child) {
            if (!parentVisited && (*child)->z() < 0) {
                parentVisited = true;
                if (const auto hit = hitParent(); hit != WindowChrome::NoRole)
                    return hit;
            }
            const auto hit = hitBranch(*child, pos, branchRole);
            if (changed()) [[unlikely]]
                return WindowChrome::Interactive;
            if (hit != WindowChrome::NoRole)
                return hit;
        }
        return parentVisited ? WindowChrome::NoRole : hitParent();
    }

    WindowChrome::Role quickHitTest(QQuickWindow *window,
                                    const QList<QPointer<QuickChromeAttached>> &m_items,
                                    const QPoint &scenePos) {
        /*
         * Outside all role areas the result is ordinary content. Avoid walking an unrelated
         * document or view on every mouse move. Candidates alone cannot determine occlusion.
         */
        const auto candidates = m_items;
        const QPointer<QQuickWindow> guard(window);
        for (auto it = candidates.crbegin(); it != candidates.crend(); ++it) {
            const auto attached = it->data();
            if (!attached || !WindowChromePrivate::isHitTestRole(attached->role()))
                continue;
            auto item = attached->item();
            if (!item || !item->isVisible() || !item->isEnabled())
                continue;
            const auto local = mapFromScene(item, scenePos);
            if (local && item->contains(*local) && guard)
                return hitBranch(window->contentItem(), scenePos, WindowChrome::NoRole);
        }
        return WindowChrome::NoRole;
    }

}
