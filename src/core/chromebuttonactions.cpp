/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "chromebuttonactions_p.h"
#include "titlebarbutton_p.h"
#include "windowchrome_p.h"

#include <QtGui/qpa/qwindowsysteminterface.h>

namespace QWK {
    ChromeButtonActions::ChromeButtonActions(WindowChromePrivate *host) : m_owner(host) {
    }
    ChromeButtonActions::~ChromeButtonActions() = default;
    QWindow *ChromeButtonActions::window() const {
        return m_owner->window();
    }
    bool ChromeButtonActions::maximizeEnabled() const {
        return m_owner->settings().isEnabled() &&
               (hasButtonHandler(WindowChrome::Maximize) || canToggleMaximized());
    }
    bool ChromeButtonActions::canToggleMaximized() const {
        static const auto button = TitleBarButton::find(WindowChrome::Maximize);
        return window() && !m_owner->isHostSizeFixed() &&
               !(window()->windowStates() & Qt::WindowFullScreen) && button &&
               button->matchesDecoration(window()->flags());
    }

    void ChromeButtonActions::updateMaximizeButton() {
        if (m_owner->attachment.isShutdown())
            return;
        const bool enabled = m_owner->publicObject()->isMaximizeButtonEnabled();
        if (std::exchange(m_maximizeButtonEnabled, enabled) != enabled)
            Q_EMIT m_owner->publicObject()->maximizeButtonEnabledChanged(enabled);
    }

    bool ChromeButtonActions::toggleMaximized() {
        if (!canToggleMaximized())
            return false;
        m_owner->setHostWindowStates(window()->windowStates() ^ Qt::WindowMaximized);
        return true;
    }

    bool ChromeButtonActions::hasButtonHandler(WindowChrome::Role role) const {
        return m_buttonHandlers.contains(role);
    }

    void ChromeButtonActions::closeWindow() {
        /*
         * QWindow::close() marks the window as closing itself, and QWidgetWindow then sends the
         * close event of QWidget::close(), which is not spontaneous. The platform plugins report
         * the close button of the system without the mark.
         */
        if (window()) {
            QWindowSystemInterface::handleCloseEvent<QWindowSystemInterface::SynchronousDelivery>(
                window());
        }
    }

    QPoint ChromeButtonActions::windowIconMenuPosition() const {
        if (!window())
            return {};
        const QRect rect = m_owner->roleRect(WindowChrome::WindowIcon);
        return window()->mapToGlobal(rect.isEmpty() ? QPoint()
                                                    : QPoint(rect.left(), rect.bottom() + 1));
    }

    void ChromeButtonActions::setHandler(Role role, const ButtonHandler &handler) {
        if (!TitleBarButton::find(role))
            return;
        if (handler)
            m_buttonHandlers.insert(role, handler);
        else
            m_buttonHandlers.remove(role);
        if (role == WindowChrome::Maximize)
            updateMaximizeButton();
    }

    void ChromeButtonActions::activate(Role role, ButtonActivation activation) {
        if (!TitleBarButton::find(role))
            return;
        const QPointer<WindowChrome> guard(m_owner->publicObject());
        // The handler is copied, because it can replace itself.
        if (const ButtonHandler handler = m_buttonHandlers.value(role))
            handler(activation);
        else
            performDefault(role, activation);
        if (guard)
            Q_EMIT m_owner->publicObject()->buttonActivated(role, activation);
    }

    void ChromeButtonActions::performDefault(Role role, ButtonActivation activation) {
        using enum WindowChrome::Role;
        using enum WindowChrome::ButtonActivation;
        const QPointer<QWindow> window = m_owner->window();
        if (!window)
            return;
        switch (role) {
            case WindowIcon:
                if (activation == DoubleClick)
                    closeWindow();
                else
                    m_owner->publicObject()->showSystemMenu(windowIconMenuPosition());
                break;

            case Help:
#if QT_CONFIG(whatsthis)
                // The platform plugins of Windows and X11 report the native help button so.
                QWindowSystemInterface::handleEnterWhatsThisEvent();
#endif
                break;

            case StayOnTop: {
                const QPointer<WindowChrome> guard(m_owner->publicObject());
                const auto previous = std::exchange(m_flagsBeforeStayOnTop, window->flags());
                m_owner->setHostFlags(m_owner->hostFlags() ^ Qt::WindowStaysOnTopHint);
                if (guard) {
                    m_flagsBeforeStayOnTop = previous;
                    Q_EMIT guard->stayOnTopToggled();
                }
                break;
            }

            case Minimize:
                m_owner->setHostWindowStates(window->windowStates() | Qt::WindowMinimized);
                break;

            case Maximize:
                toggleMaximized();
                break;

            case FullScreen: {
                const Qt::WindowStates states = window->windowStates();
                m_owner->setHostWindowStates((states & Qt::WindowFullScreen)
                                                 ? states & ~Qt::WindowFullScreen
                                                 : (states & ~Qt::WindowMinimized) |
                                                       Qt::WindowFullScreen);
                break;
            }

            case Close:
                closeWindow();
                break;

            default:
                break;
        }
    }

}
