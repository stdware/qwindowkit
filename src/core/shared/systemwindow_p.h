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
#include <QtGui/QCursor>
#include <QtGui/QWindow>

#include <QWKCore/private/qwkglobal_p.h>

#include <algorithm>

namespace QWK {

    /*
     * The grabbed point of the title bar remains on an available screen area, also for a custom
     * title bar away from the top edge. Each screen is checked separately, because the bounding
     * rectangle of the virtual desktop can contain gaps. An inset of 16 device-independent pixels
     * leaves room to grab the title bar again, and a screen smaller than the inset uses its center.
     * An oversized window is not fitted into the screen.
     */
    [[nodiscard]] inline QPoint reachableWindowPosition(const QPoint &position,
                                                        const QPoint &grabOffset,
                                                        const QList<QRect> &availableAreas) {
        const QPoint grabPosition = position + grabOffset;
        QPoint bestPosition = position;
        double bestDistance = -1;
        for (const auto &area : availableAreas) {
            if (area.isEmpty())
                continue;
            const int insetX = std::min<int>(16, (area.width() - 1) / 2);
            const int insetY = std::min<int>(16, (area.height() - 1) / 2);
            // The area is not empty, therefore every lower bound is at most its upper bound.
            const QPoint reachableGrab(
                std::clamp(grabPosition.x(), area.left() + insetX, area.right() - insetX),
                std::clamp(grabPosition.y(), area.top() + insetY, area.bottom() - insetY));
            const double dx = double(reachableGrab.x()) - grabPosition.x();
            const double dy = double(reachableGrab.y()) - grabPosition.y();
            const double distance = dx * dx + dy * dy;
            if (bestDistance < 0 || distance < bestDistance) {
                bestDistance = distance;
                bestPosition = position + (reachableGrab - grabPosition);
            }
        }
        // Without valid screen data, the position remains unchanged.
        return bestPosition;
    }

    /*
     * Emulation of a system move or resize with geometry changes. The manipulator filters the
     * events of the window, applies each mouse move until the mouse button is released, and
     * deletes itself afterwards.
     */
    class QWK_CORE_EXPORT WindowManipulator : public QObject {
        Q_OBJECT
    public:
        WindowManipulator(QWindow *targetWindow, const QPoint &mousePosition);
        ~WindowManipulator() override;

    protected:
        // Applies the mouse move by delta from the initial mouse position.
        virtual void mouseMoved(const QPoint &delta) = 0;

        // Called after the manipulation ends at the release of the mouse button.
        virtual void finished();

        bool eventFilter(QObject *obj, QEvent *event) override;

        const QPointer<QWindow> target;
        const QPoint initialMousePosition;

    private:
        bool operationComplete = false;

        Q_DISABLE_COPY_MOVE(WindowManipulator)
    };

    class QWK_CORE_EXPORT WindowMoveManipulator : public WindowManipulator {
        Q_OBJECT
    public:
        explicit WindowMoveManipulator(QWindow *targetWindow,
                                       const QPoint &mousePosition = QCursor::pos());
        ~WindowMoveManipulator() override;

    protected:
        [[nodiscard]] virtual QList<QRect> availableScreenGeometries() const;

        void mouseMoved(const QPoint &delta) override;
        void finished() override;

    private:
        QPoint initialWindowPosition;
        QPoint grabOffset;

        Q_DISABLE_COPY_MOVE(WindowMoveManipulator)
    };

    class QWK_CORE_EXPORT WindowResizeManipulator final : public WindowManipulator {
        Q_OBJECT
    public:
        WindowResizeManipulator(QWindow *targetWindow, Qt::Edges edges);
        ~WindowResizeManipulator() override;

    protected:
        void mouseMoved(const QPoint &delta) override;

    private:
        QRect initialWindowRect;
        Qt::Edges resizeEdges;

        Q_DISABLE_COPY_MOVE(WindowResizeManipulator)
    };

    /*
     * QWindow::startSystemResize() returns false on macOS, and both functions return false in the
     * Unity desktop environment on Linux. If the system move or resize fails, a manipulator
     * emulates it with geometry changes.
     */

    /** @brief Starts a system move of a window, or its emulation if the system rejects it. */
    QWK_CORE_EXPORT void startSystemMove(QWindow *window, QObject *owner = nullptr);

    /** @brief Starts a system resize of a window, or its emulation if the system rejects it. */
    QWK_CORE_EXPORT void startSystemResize(QWindow *window, Qt::Edges edges,
                                           QObject *owner = nullptr);

}
