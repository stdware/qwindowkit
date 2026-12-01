// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
// SPDX-License-Identifier: Apache-2.0

#include "quickwindowagent.h"
#include "quickwindowagent_p.h"

#include <QtQuick/QQuickWindow>
#include <QtQuick/private/qquickanchors_p.h>

#include "quickitemdelegate_p.h"

namespace QWK {

    /*!
        \class QuickWindowAgent
        \brief QuickWindowAgent is the window agent for QtQuick.

        It provides interfaces for QtQuick and processes some Qt events related to the QQuickItem
        instance. The usage of all APIs is consistent with the \a Widgets module.
    */

    QuickWindowAgentPrivate::QuickWindowAgentPrivate() = default;

    QuickWindowAgentPrivate::~QuickWindowAgentPrivate() {
#if defined(Q_OS_WINDOWS) && QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)
        // Runs before the base destructor releases the context, so the
        // BorderItem teardown (itemChange -> updateGeometry -> context) is
        // still safe; QPointer guards the case where the item was already
        // destroyed together with its visual QObject parent.
        delete win10BorderItem.data();
#endif
    }

    void QuickWindowAgentPrivate::init() {
    }

    QuickWindowAgent::QuickWindowAgent(QObject *parent)
        : QuickWindowAgent(*new QuickWindowAgentPrivate(), parent) {
    }

    QuickWindowAgent::~QuickWindowAgent() = default;

    bool QuickWindowAgent::setup(QQuickWindow *window) {
        Q_ASSERT(window);
        if (!window) {
            return false;
        }

        Q_D(QuickWindowAgent);
        if (d->hostWindow) {
            return false;
        }

        d->setup(window, new QuickItemDelegate());
        d->hostWindow = window;

#if defined(Q_OS_WINDOWS) && QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)
        d->setupWindows10BorderWorkaround();
#endif
        return true;
    }

    QQuickItem *QuickWindowAgent::titleBar() const {
        Q_D(const QuickWindowAgent);
        return static_cast<QQuickItem *>(d->context->titleBar());
    }

    /*!
        Sets the title bar item to \a item. Passing \c nullptr removes the title bar. All system
        buttons and hit-test visible items are unset when the title bar changes. The title bar
        is unset in the same way when it is destroyed.

        A system button or hit-test visible item must be unset before it is moved out of the
        title bar, see \sa setSystemButton and \sa setHitTestVisible. The title bar must be set to
        \c nullptr before it is moved out of the window.
    */
    void QuickWindowAgent::setTitleBar(QQuickItem *item) {
        Q_D(QuickWindowAgent);
        d->replaceTitleBar(item);
    }

    void QuickWindowAgentPrivate::notifyTitleBarReplaced(QObject *item,
                                                         const SystemButtonList &clearedButtons) {
        Q_Q(QuickWindowAgent);
        for (const auto &entry : clearedButtons) {
            Q_EMIT q->systemButtonChanged(entry.first, nullptr);
        }
#ifdef Q_OS_MAC
        q->setSystemButtonArea(nullptr);
#endif
        Q_EMIT q->titleBarWidgetChanged(static_cast<QQuickItem *>(item));
    }

    // The macOS updates are queued, so that they run after the destruction finishes.
    void QuickWindowAgentPrivate::notifyTitleBarDestroyed(const SystemButtonList &clearedButtons) {
        Q_Q(QuickWindowAgent);
        for (const auto &entry : clearedButtons) {
            Q_EMIT q->systemButtonChanged(entry.first, nullptr);
        }
        Q_EMIT q->titleBarWidgetChanged(nullptr);
#ifdef Q_OS_MAC
        QMetaObject::invokeMethod(
            q, [q] { q->setSystemButtonArea(nullptr); }, Qt::QueuedConnection);
#endif
    }

    QQuickItem *QuickWindowAgent::systemButton(SystemButton button) const {
        Q_D(const QuickWindowAgent);
        return static_cast<QQuickItem *>(d->context->systemButton(button));
    }

    /*!
        Sets \a item as the system button of the given type. Passing \c nullptr unsets the system
        button of this type. A system button receives mouse events on the title bar, so calling
        \sa setHitTestVisible for \a item is not required.

        While \a item is the system button, it must be a child or descendant of the title bar item.
        To move \a item out of the title bar, first call this function with \c nullptr for the same
        button type. Moving a system button out of the title bar is not supported.
    */
    void QuickWindowAgent::setSystemButton(SystemButton button, QQuickItem *item) {
        Q_D(QuickWindowAgent);
        if (!d->context->setSystemButton(button, item)) {
            return;
        }
        Q_EMIT systemButtonChanged(button, item);
    }

#if (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
    bool QuickWindowAgent::isHitTestVisible(QQuickItem *item) const
#else
    bool QuickWindowAgent::isHitTestVisible(const QQuickItem *item) const
#endif
    {
        Q_D(const QuickWindowAgent);
        return d->context->isHitTestVisible(item);
    }

    /*!
        Makes \a item able to receive mouse events on the title bar if \a visible is \c true.
        Otherwise, \a item no longer receives them.

        While \a item is hit-test visible, it must be a child or descendant of the title bar item.
        To move \a item out of the title bar, first call this function with \a visible set to
        \c false.
    */
    void QuickWindowAgent::setHitTestVisible(QQuickItem *item, bool visible) {
        Q_D(QuickWindowAgent);
        d->context->setHitTestVisible(item, visible);
    }

    /*!
        \internal
    */
    QuickWindowAgent::QuickWindowAgent(QuickWindowAgentPrivate &d, QObject *parent)
        : WindowAgentBase(d, parent) {
        d.init();
    }

}
