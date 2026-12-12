/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickdrawnborder_p.h"

#include <QtQuick/QQuickWindow>
#include <QtQuick/private/qquickrectangle_p.h>

#include <limits>

#include "quickchrome.h"
#include "quickchrome_p.h"

using namespace Qt::StringLiterals;

namespace QWK {

    QuickDrawnBorder::QuickDrawnBorder(QuickChromePrivate *owner)
        : DrawnBorder(owner), m_owner(owner),
          m_item(new QQuickRectangle(owner->quickWindow()->contentItem())) {
        const auto window = owner->quickWindow();
        const auto content = window->contentItem();
        m_item->setObjectName(u"qwk-drawn-border"_s);
        m_item->setColor(Qt::transparent);
        m_item->border()->setPixelAligned(false);
        m_item->setZ((std::numeric_limits<int>::max)());
        connect(content, &QQuickItem::widthChanged, this, [this] { update(); });
        connect(content, &QQuickItem::heightChanged, this, [this] { update(); });
        connect(window, &QWindow::activeChanged, this, [this] { update(); });
        connect(window, &QWindow::windowStateChanged, this, [this] { update(); });
    }

    QuickDrawnBorder::~QuickDrawnBorder() {
        // The content item deletes its children itself while the window is destroyed.
        if (m_owner->isHostBeingDestroyed())
            return;
        m_owner->quickWindow()->removeEventFilter(this);
        delete m_item.data();
    }

    bool QuickDrawnBorder::render(const QColor &color, qreal width, qreal radius) {
        const auto item = m_item;
        if (!item)
            return false;
        item->setSize(m_owner->quickWindow()->contentItem()->size());
        if (color.isValid()) {
            if (item)
                item->setRadius(radius);
            if (item)
                item->border()->setWidth(width);
            if (item)
                item->border()->setColor(color);
        }
        if (item)
            item->setVisible(color.isValid());
        return item && color.isValid();
    }

}
