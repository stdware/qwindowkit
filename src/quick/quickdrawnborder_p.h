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
#include <QWKCore/private/drawnborder_p.h>

QT_BEGIN_NAMESPACE
class QQuickRectangle;
QT_END_NAMESPACE

namespace QWK {

    class QuickChromePrivate;

    /**
     * @brief Component of a Qt Quick window without a system border that draws the window
     *        border.
     *
     * The component keeps a rectangle above the content of the window and updates its size,
     * its color and its visibility from DrawnBorder::colorFor() at every change of
     * the size, the activation, the states and the border settings.
     */
    class QuickDrawnBorder final : public DrawnBorder {
        Q_OBJECT
    public:
        explicit QuickDrawnBorder(QuickChromePrivate *owner);
        ~QuickDrawnBorder() override;

    private:
        [[nodiscard]] bool render(const QColor &color, qreal width, qreal radius) override;

        QuickChromePrivate *const m_owner;
        QPointer<QQuickRectangle> m_item;

        Q_DISABLE_COPY_MOVE(QuickDrawnBorder)
    };

}
