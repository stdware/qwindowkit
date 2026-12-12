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
#include <QtWidgets/QWidget>

namespace QWK {

    class WidgetChromePrivate;

    /**
     * @brief Child widget of the window that paints the drawn border along its edges.
     *
     * The widget covers the window, is transparent for the mouse input and takes no part in the
     * hit test, because QWidget::childAt() skips widgets with @c Qt::WA_TransparentForMouseEvents.
     */
    class DrawnBorderWidget final : public QWidget {
        Q_OBJECT
    public:
        explicit DrawnBorderWidget(QWidget *window);
        ~DrawnBorderWidget() override;

        /** @brief Sets the border color, width and outer radius and schedules a repaint. */
        void setBorder(const QColor &color, qreal width, qreal radius);

        [[nodiscard]] QColor color() const {
            return m_color;
        }

        [[nodiscard]] qreal borderWidth() const {
            return m_width;
        }

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        QColor m_color;
        qreal m_width = 0;
        qreal m_radius = 0;

        Q_DISABLE_COPY_MOVE(DrawnBorderWidget)
    };

    /**
     * @brief Component of a widget window without a system border that draws the window border.
     *
     * The component keeps a DrawnBorderWidget above the other children of the window and updates
     * its geometry, its color and its visibility from DrawnBorder::colorFor() at
     * every change of the size, the activation, the states and the border settings.
     */
    class WidgetDrawnBorder final : public DrawnBorder {
        Q_OBJECT
    public:
        explicit WidgetDrawnBorder(WidgetChromePrivate *owner);
        ~WidgetDrawnBorder() override;

    protected:
        bool eventFilter(QObject *obj, QEvent *event) override;

    private:
        [[nodiscard]] bool render(const QColor &color, qreal width, qreal radius) override;

        /** @brief Raises the border widget when control returns to the event loop. */
        void scheduleRaise();

        WidgetChromePrivate *const m_owner;
        QPointer<DrawnBorderWidget> m_widget;
        bool m_raisePending = false;

        Q_DISABLE_COPY_MOVE(WidgetDrawnBorder)
    };

}
