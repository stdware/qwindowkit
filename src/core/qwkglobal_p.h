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

#include <QtCore/QObject>
#include <QtCore/QLoggingCategory>
#include <QtGui/QMouseEvent>

#include <QWKCore/qwkglobal.h>

/**
 * @brief Logging category @c qwindowkit, which reports rejected settings and native failures.
 */
QWK_CORE_EXPORT Q_DECLARE_LOGGING_CATEGORY(qWindowKitLog)

#define QWK_DEBUG   qCDebug(qWindowKitLog)
#define QWK_WARNING qCWarning(qWindowKitLog)

/**
 * @brief Packs four 8-bit channels into the 0xAARRGGBB layout of @c QRgb.
 */
#define MAKE_RGBA_COLOR(r, g, b, a)                                                                \
    ((quint32) (((a) & 0xFF) << 24) | (((r) & 0xFF) << 16) | (((g) & 0xFF) << 8) | ((b) & 0xFF))

    namespace QWK {

    /** @brief Returns whether a client mouse event participates in caption input. */
    [[nodiscard]] inline constexpr bool isWindowMouseEvent(QEvent::Type type) {
        return type >= QEvent::MouseButtonPress && type <= QEvent::MouseMove;
    }

    /** @brief Returns the nearer resize edge on an axis, or zero outside both strips. */
    template <typename Edge>
    [[nodiscard]] constexpr Edge resizeEdge(int position, int extent, int thickness, Edge first,
                                            Edge last) {
        // Opposite strips can overlap. The leading edge wins a tie.
        const qint64 opposite = qint64(extent) - 1 - position;
        if (position <= opposite)
            return position < thickness ? first : Edge{};
        return opposite < thickness ? last : Edge{};
    }

    /**
     * @brief Returns the position of a mouse event in the coordinates of its window, rounded to
     *        integers.
     */
    [[nodiscard]] inline QPoint mouseEventScenePos(const QMouseEvent &event) {
        return event.scenePosition().toPoint();
    }

    /**
     * @brief Returns the global position of a mouse event, rounded to integers.
     */
    [[nodiscard]] inline QPoint mouseEventGlobalPos(const QMouseEvent &event) {
        return event.globalPosition().toPoint();
    }

    /**
     * @brief Passes an event to the event filters of a receiver that follow a given filter.
     *
     * The function reproduces the filter loop of @c QCoreApplication, so that a filter can let the
     * remaining filters and the receiver process an event before the filter acts on the result.
     *
     * @param currentFilter The filter whose successors receive the event.
     * @param receiver The object that the filters are installed on.
     * @param event The event.
     * @return @c true if one of the following filters filters the event, and @c false otherwise.
     */
    QWK_CORE_EXPORT bool forwardObjectEventFilters(QObject * currentFilter, QObject * receiver,
                                                   QEvent * event);
}
