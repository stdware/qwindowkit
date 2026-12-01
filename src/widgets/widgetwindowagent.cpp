// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
// SPDX-License-Identifier: Apache-2.0

#include "widgetwindowagent.h"
#include "widgetwindowagent_p.h"

#include <QtGui/QtEvents>
#include <QtGui/QPainter>
#include <QtCore/QDebug>

#include "widgetitemdelegate_p.h"

namespace QWK {

    /*!
        \class WidgetWindowAgent
        \brief WindowAgentBase is the window agent for QtWidgets.

        It provides interfaces for QtWidgets and processes some Qt events related to the QWidget
        instance.
    */

    WidgetWindowAgentPrivate::WidgetWindowAgentPrivate() = default;

    WidgetWindowAgentPrivate::~WidgetWindowAgentPrivate() = default;

    /*!
        Constructs a widget agent, it's better to set the widget to setup as \a parent.
    */
    WidgetWindowAgent::WidgetWindowAgent(QObject *parent)
        : WidgetWindowAgent(*new WidgetWindowAgentPrivate(), parent) {
    }

    /*!
        Destructor.
    */
    WidgetWindowAgent::~WidgetWindowAgent() = default;

    /*!
        Installs the window agent on the widget. The window agent will take over some of the window
        events, making the window look frameless.
    */
    bool WidgetWindowAgent::setup(QWidget *w) {
        Q_ASSERT(w);
        if (!w) {
            return false;
        }

#if defined(_DEBUG) || !defined(NDEBUG)
        if (w->inherits("QDockWidget")) {
            qWarning()
                << "QWK::WidgetWindowAgent: QWindowKit does not support QDockWidget as top window.";
        }
#endif

        Q_D(WidgetWindowAgent);
        if (d->context) {
            return false;
        }

        // Qt will create invisible native window container for native QWidget
        // without this attribute, and this behavior will break QWK functionality.
        // So far enabling this attribute is a must for QWK users.
        w->setAttribute(Qt::WA_DontCreateNativeAncestors);
        // Make sure the native window handle is actually created before we apply
        // various hooks.
        // w->setAttribute(Qt::WA_NativeWindow); // ### FIXME: Check

        d->setup(w, new WidgetItemDelegate());

#ifdef Q_OS_MAC
        d->setupCocoaWindow();
#endif
#if defined(Q_OS_WINDOWS) && QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)
        d->setupWindows10BorderWorkaround();
#endif
        return true;
    }

    /*!
        Returns the title bar widget.
    */
    QWidget *WidgetWindowAgent::titleBar() const {
        Q_D(const WidgetWindowAgent);
        return static_cast<QWidget *>(d->context->titleBar());
    }

    /*!
        Sets the title bar widget to \a w. Passing \c nullptr removes the title bar. All system
        buttons and hit-test visible widgets are unset when the title bar changes. The title bar
        is unset in the same way when it is destroyed. The registered objects are not deleted.
        Setting the current title bar again changes nothing and emits no signal.

        A system button or hit-test visible widget must be unset before it is moved out of the
        title bar, see \sa setSystemButton and \sa setHitTestVisible. The title bar must be set to
        \c nullptr before it is moved out of the window.

        Hit tests ignore the title bar in the cases listed in the hit-test rules of
        WindowAgentBase. An ignored title bar disables dragging and all system buttons.
    */
    void WidgetWindowAgent::setTitleBar(QWidget *w) {
        Q_D(WidgetWindowAgent);
        d->replaceTitleBar(w);
    }

    void WidgetWindowAgentPrivate::notifyTitleBarReplaced(QObject *item,
                                                          const SystemButtonList &clearedButtons) {
        Q_Q(WidgetWindowAgent);
        for (const auto &entry : clearedButtons) {
            Q_EMIT q->systemButtonChanged(entry.first, nullptr);
        }
#ifdef Q_OS_MAC
        q->setSystemButtonArea(nullptr);
        updateCocoaTitleBar();
#endif
        Q_EMIT q->titleBarChanged(static_cast<QWidget *>(item));
    }

    // The macOS updates are queued, so that they run after the destruction finishes.
    void WidgetWindowAgentPrivate::notifyTitleBarDestroyed(const SystemButtonList &clearedButtons) {
        Q_Q(WidgetWindowAgent);
        for (const auto &entry : clearedButtons) {
            Q_EMIT q->systemButtonChanged(entry.first, nullptr);
        }
        Q_EMIT q->titleBarChanged(nullptr);
#ifdef Q_OS_MAC
        QMetaObject::invokeMethod(
            q,
            [this, q] {
                q->setSystemButtonArea(nullptr);
                updateCocoaTitleBar();
            },
            Qt::QueuedConnection);
#endif
    }

    /*!
        Returns the system button of the given type, or nullptr for Unknown or an
        out-of-range type. QuickWindowAgent uses the same rule.
    */
    QWidget *WidgetWindowAgent::systemButton(SystemButton button) const {
        Q_D(const WidgetWindowAgent);
        return static_cast<QWidget *>(d->context->systemButton(button));
    }

    /*!
        Sets \a w as the system button of the given type. Passing \c nullptr unsets the system
        button of this type. A system button receives mouse events on the title bar, so calling
        \sa setHitTestVisible for \a w is not required.

        While \a w is the system button, it must be a child or descendant of the title bar widget.
        To move \a w out of the title bar, first call this function with \c nullptr for the same
        button type. Moving a system button out of the title bar is not supported.

        Unknown and out-of-range types are ignored without emitting systemButtonChanged. Setting
        an unchanged registration does not emit a signal. QuickWindowAgent follows the same rules,
        after Qt converts a QML argument to the int type of the enumeration.

        Only the part of the button inside the title bar acts as a system button. The other
        hit-test rules are listed in WindowAgentBase.
    */
    void WidgetWindowAgent::setSystemButton(SystemButton button, QWidget *w) {
        Q_D(WidgetWindowAgent);
        if (!d->context->setSystemButton(button, w)) {
            return;
        }
        Q_EMIT systemButtonChanged(button, w);
    }

    /*!
        Returns \a true if the widget can receive mouse events on title bar.
    */
    bool WidgetWindowAgent::isHitTestVisible(const QWidget *w) const {
        Q_D(const WidgetWindowAgent);
        return d->context->isHitTestVisible(w);
    }

    /*!
        Makes \a w able to receive mouse events on the title bar if \a visible is \c true.
        Otherwise, \a w no longer receives them.

        While \a w is hit-test visible, it must be a child or descendant of the title bar widget.
        To move \a w out of the title bar, you should call this function with \a visible set to
        \c false first.

        A widget ignored by the hit-test rules of WindowAgentBase, for example a hidden or
        disabled widget, remains registered, but its area is part of the draggable title bar
        until the widget can receive mouse events again. A fully transparent widget is not
        ignored.
    */
    void WidgetWindowAgent::setHitTestVisible(QWidget *w, bool visible) {
        Q_D(WidgetWindowAgent);
        d->context->setHitTestVisible(w, visible);
    }

    /*!
        \internal
    */
    WidgetWindowAgent::WidgetWindowAgent(WidgetWindowAgentPrivate &d, QObject *parent)
        : WindowAgentBase(d, parent) {
    }

    /*!
        \fn void WidgetWindowAgent::titleBarChanged(const QWidget *w)

        This signal is emitted when the title bar widget is replaced.
    */

    /*!
        \fn void WidgetWindowAgent::systemButtonChanged(SystemButton button, const QWidget *w)

        This signal is emitted when a system button is replaced.
    */

}
