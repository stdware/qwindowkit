/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "widgetdrawnborder_p.h"

#include <QtCore/QEvent>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

#include <algorithm>

#include "widgetchrome.h"
#include "widgetchrome_p.h"

using namespace Qt::StringLiterals;

namespace QWK {

    DrawnBorderWidget::DrawnBorderWidget(QWidget *window) : QWidget(window) {
        setObjectName(u"qwk-drawn-border"_s);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
    }

    DrawnBorderWidget::~DrawnBorderWidget() = default;

    void DrawnBorderWidget::setBorder(const QColor &color, qreal width, qreal radius) {
        if (m_color == color && m_width == width && m_radius == radius)
            return;
        m_color = color;
        m_width = width;
        m_radius = radius;
        update();
    }

    void DrawnBorderWidget::paintEvent([[maybe_unused]] QPaintEvent *event) {
        if (!m_color.isValid() || m_width <= 0)
            return;
        // The odd-even fill paints translucent corners once, even for a very wide border.
        const QRectF outer = rect();
        const QRectF inner = outer.adjusted(m_width, m_width, -m_width, -m_width);
        QPainterPath path;
        path.addRoundedRect(outer, m_radius, m_radius);
        if (!inner.isEmpty()) {
            const qreal radius = std::max<qreal>(0, m_radius - m_width);
            path.addRoundedRect(inner, radius, radius);
        }
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, m_radius > 0);
        painter.fillPath(path, m_color);
    }

    WidgetDrawnBorder::WidgetDrawnBorder(WidgetChromePrivate *owner)
        : DrawnBorder(owner), m_owner(owner), m_widget(new DrawnBorderWidget(owner->widget())) {
    }

    WidgetDrawnBorder::~WidgetDrawnBorder() {
        // The window deletes its children itself while it is destroyed.
        if (m_owner->isHostBeingDestroyed())
            return;
        m_owner->widget()->removeEventFilter(this);
        delete m_widget.data();
    }

    bool WidgetDrawnBorder::eventFilter(QObject *obj, QEvent *event) {
        switch (event->type()) {
            case QEvent::Resize:
            case QEvent::Show:
            case QEvent::ActivationChange:
            case QEvent::WindowStateChange:
            case QEvent::WinIdChange:
                update();
                break;
            case QEvent::ChildAdded:
            case QEvent::ChildPolished:
                scheduleRaise();
                break;
            default:
                return DrawnBorder::eventFilter(obj, event);
        }
        return false;
    }

    bool WidgetDrawnBorder::render(const QColor &color, qreal width, qreal radius) {
        const auto widget = m_widget;
        if (!widget)
            return false;
        widget->setGeometry(m_owner->widget()->rect());
        if (widget && color.isValid())
            widget->setBorder(color, width, radius);
        if (widget)
            widget->setVisible(color.isValid());
        if (widget && color.isValid())
            widget->raise();
        return widget && color.isValid();
    }

    void WidgetDrawnBorder::scheduleRaise() {
        if (m_raisePending)
            return;
        m_raisePending = true;
        /*
         * A child that is added or polished can be placed above the border, and the event arrives
         * while Qt changes the widget tree.
         */
        QMetaObject::invokeMethod(
            this,
            [this] {
                m_raisePending = false;
                if (m_widget && m_widget->isVisible())
                    m_widget->raise();
            },
            Qt::QueuedConnection);
    }

}
