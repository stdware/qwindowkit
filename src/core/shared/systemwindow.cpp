/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "systemwindow_p.h"

#include <QtCore/QPointer>
#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QScreen>

#include <algorithm>
#include <optional>

namespace QWK {

    /** @brief Starts a move if no edges are supplied, or a resize otherwise. */
    static void startOperation(QWindow *window, [[maybe_unused]] QObject *owner,
                               std::optional<Qt::Edges> edges) {
        if (!window) [[unlikely]]
            return;
#if defined(Q_OS_LINUX) || defined(Q_OS_MACOS)
        const QPointer<QWindow> target(window);
        const QPointer<QObject> context(owner ? owner : window);
#endif
        if (edges ? window->startSystemResize(*edges) : window->startSystemMove())
            return;
#if defined(Q_OS_LINUX) || defined(Q_OS_MACOS)
        if (!target || !context) [[unlikely]]
            return;
        if (edges)
            (new WindowResizeManipulator(window, *edges))->setParent(context);
#  if defined(Q_OS_LINUX)
        else
            (new WindowMoveManipulator(window))->setParent(context);
#  endif
#endif
    }

    void startSystemMove(QWindow *window, QObject *owner) {
        startOperation(window, owner, std::nullopt);
    }

    void startSystemResize(QWindow *window, Qt::Edges edges, QObject *owner) {
        startOperation(window, owner, edges);
    }

    WindowManipulator::WindowManipulator(QWindow *targetWindow, const QPoint &mousePosition)
        : QObject(targetWindow), target(targetWindow), initialMousePosition(mousePosition) {
        // The Quick application filter consumes moves before filters installed on the window.
        qApp->installEventFilter(this);
        connect(targetWindow, &QObject::destroyed, this, &QObject::deleteLater);
    }

    WindowManipulator::~WindowManipulator() = default;

    void WindowManipulator::finished() {
    }

    bool WindowManipulator::eventFilter(QObject *obj, QEvent *event) {
        if (operationComplete || obj != target) {
            return false;
        }
        const auto type = event->type();
        if (type == QEvent::MouseMove) {
            const auto mouse = static_cast<QMouseEvent *>(event);
            if (mouse->buttons() & Qt::LeftButton) {
                mouseMoved(mouseEventGlobalPos(*mouse) - initialMousePosition);
                return true;
            }
            // A missing release must not turn the next hover into a drag.
        } else if (type == QEvent::MouseButtonRelease || type == QEvent::MouseButtonPress) {
            if (static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton)
                return false;
        } else if (type != QEvent::Hide && type != QEvent::PlatformSurface) {
            return false;
        }
        // End before finished(), because a geometry change can deliver synchronous events.
        operationComplete = true;
        qApp->removeEventFilter(this);
        deleteLater();
        const QPointer<QObject> receiver(obj);
        if (type == QEvent::MouseButtonRelease || type == QEvent::MouseMove)
            finished();
        return !receiver;
    }

    WindowMoveManipulator::WindowMoveManipulator(QWindow *targetWindow, const QPoint &mousePosition)
        : WindowManipulator(targetWindow, mousePosition),
          initialWindowPosition(targetWindow->position()) {
        const QPoint offset = initialMousePosition - initialWindowPosition;
        grabOffset = QPoint(std::clamp(offset.x(), 0, std::max<int>(0, target->width() - 1)),
                            std::clamp(offset.y(), 0, std::max<int>(0, target->height() - 1)));
    }

    WindowMoveManipulator::~WindowMoveManipulator() = default;

    QList<QRect> WindowMoveManipulator::availableScreenGeometries() const {
        QList<QRect> areas;
        const auto screen = target->screen();
        /*
         * The current screen wins a tie of equal distances. The screens are queried at the
         * release, so that the removal of a screen and changes of the work area during the drag
         * apply.
         */
        if (screen)
            areas.append(screen->availableGeometry());
        const auto screens = screen ? screen->virtualSiblings() : QGuiApplication::screens();
        for (const auto sibling : screens) {
            if (sibling != screen)
                areas.append(sibling->availableGeometry());
        }
        return areas;
    }

    void WindowMoveManipulator::mouseMoved(const QPoint &delta) {
        target->setPosition(initialWindowPosition + delta);
    }

    void WindowMoveManipulator::finished() {
        const QPoint position =
            reachableWindowPosition(target->position(), grabOffset, availableScreenGeometries());
        if (position != target->position())
            target->setPosition(position);
    }

    WindowResizeManipulator::WindowResizeManipulator(QWindow *targetWindow, Qt::Edges edges)
        : WindowManipulator(targetWindow, QCursor::pos()),
          initialWindowRect(targetWindow->geometry()), resizeEdges(edges) {
    }

    WindowResizeManipulator::~WindowResizeManipulator() = default;

    void WindowResizeManipulator::mouseMoved(const QPoint &delta) {
        // QWindow::setGeometry() does not enforce size limits. Both qBound() and std::clamp()
        // require an ordered range. Honor the minimum if the application's limits conflict.
        const QSize minimum = target->minimumSize().expandedTo({1, 1});
        const QSize maximum = target->maximumSize().expandedTo(minimum);
        const auto resized = [](int length, int movement, bool leading, int lower, int upper) {
            const qint64 change = leading ? -qint64(movement) : qint64(movement);
            return int(std::clamp<qint64>(length + change, lower, upper));
        };

        QRect windowRect = initialWindowRect;
        if (resizeEdges & (Qt::LeftEdge | Qt::RightEdge)) {
            const bool left = resizeEdges.testFlag(Qt::LeftEdge);
            windowRect.setWidth(resized(initialWindowRect.width(), delta.x(), left, minimum.width(),
                                        maximum.width()));
            if (left)
                windowRect.moveRight(initialWindowRect.right());
        }
        if (resizeEdges & (Qt::TopEdge | Qt::BottomEdge)) {
            const bool top = resizeEdges.testFlag(Qt::TopEdge);
            windowRect.setHeight(resized(initialWindowRect.height(), delta.y(), top,
                                         minimum.height(), maximum.height()));
            if (top)
                windowRect.moveBottom(initialWindowRect.bottom());
        }
        target->setGeometry(windowRect);
    }

}
