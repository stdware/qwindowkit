/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "windowchromewatcher_p.h"

#include <QtCore/QApplicationStatic>
#include <QtCore/QScopeGuard>
#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QStyleHints>

#include "platformbackend_p.h"
#include "qwkglobal_p.h"
#include "titlebarbutton_p.h"
#include "windowchrome_p.h"

namespace QWK {

    /**
     * @brief Owns automatic button input for exactly one native attachment.
     *
     * The former queue used the chrome as its context. A pending close could therefore reach
     * a new attachment after disabling and enabling the chrome. Destruction of this context
     * cancels the press, the icon timer and every queued activation together.
     */
    class ButtonInput final : public QObject {
        Q_OBJECT
    public:
        explicit ButtonInput(WindowChrome *chrome) : m_chrome(chrome) {
            m_iconTimer.setSingleShot(true);
            connect(&m_iconTimer, &QTimer::timeout, this, [chrome] {
                chrome->activateButton(WindowChrome::WindowIcon, WindowChrome::Click);
            });
        }
        ~ButtonInput() override;

        void handle(const QMouseEvent *event, const WindowChromeWatcher &watcher);
        void cancelPress();

        void schedule(WindowChrome::Role role, WindowChrome::ButtonActivation activation);

    private:
        WindowChrome *const m_chrome;
        WindowChrome::Role m_pressedButton = WindowChrome::NoRole;
        QTimer m_iconTimer;

        Q_DISABLE_COPY_MOVE(ButtonInput)
    };

    ButtonInput::~ButtonInput() = default;

    void ButtonInput::cancelPress() {
        m_pressedButton = WindowChrome::NoRole;
    }

    void ButtonInput::handle(const QMouseEvent *event, const WindowChromeWatcher &watcher) {
        if (event->button() != Qt::LeftButton)
            return;
        const QPointer<ButtonInput> guard(this);
        const WindowChrome::Role role = watcher.mouseRole(event);
        if (!guard)
            return;
        switch (event->type()) {
            case QEvent::MouseButtonPress:
                m_pressedButton = TitleBarButton::find(role) ? role : WindowChrome::NoRole;
                break;

            case QEvent::MouseButtonDblClick:
                /*
                 * Qt delivers the second press of a double click as a press followed by this
                 * event, therefore the press has recorded the role already.
                 */
                if (role == WindowChrome::WindowIcon && m_pressedButton == role &&
                    m_iconTimer.isActive()) {
                    m_pressedButton = WindowChrome::NoRole;
                    m_iconTimer.stop();
                    schedule(role, WindowChrome::DoubleClick);
                }
                break;

            case QEvent::MouseButtonRelease: {
                const auto pressed = std::exchange(m_pressedButton, WindowChrome::NoRole);
                if (pressed == WindowChrome::NoRole || role != pressed)
                    break;
                if (role != WindowChrome::WindowIcon) {
                    schedule(role, WindowChrome::Click);
                    break;
                }
                m_iconTimer.start(QGuiApplication::styleHints()->mouseDoubleClickInterval());
                break;
            }

            default:
                break;
        }
    }

    void ButtonInput::schedule(WindowChrome::Role role, WindowChrome::ButtonActivation activation) {
        const auto q = m_chrome;
        QMetaObject::invokeMethod(
            this, [q, role, activation] { q->activateButton(role, activation); },
            Qt::QueuedConnection);
    }

    /*
     * Quick Controls can deliver a press to the scene and consume the event in a window
     * filter installed after the chrome. Application filters run before all window filters.
     * One lookup per mouse event avoids a separate application filter for every Quick window.
     */
    class WindowMouseFilter final : public QObject {
        Q_OBJECT
    public:
        WindowMouseFilter() = default;
        ~WindowMouseFilter() override;

        void add(QObject *target, WindowChromeWatcher *watcher) {
            const bool first = m_watchers.isEmpty();
            m_watchers.insert(target, watcher);
            if (first)
                QCoreApplication::instance()->installEventFilter(this);
        }

        void remove(QObject *target, WindowChromeWatcher *watcher) {
            if (m_watchers.value(target) != watcher)
                return;
            m_watchers.remove(target);
            if (m_watchers.isEmpty() && QCoreApplication::instance())
                QCoreApplication::instance()->removeEventFilter(this);
        }

    protected:
        bool eventFilter(QObject *obj, QEvent *event) override {
            if (!isWindowMouseEvent(event->type()))
                return false;
            const auto watcher = m_watchers.value(obj);
            return watcher && watcher->dispatch(obj, event);
        }

    private:
        QHash<QObject *, WindowChromeWatcher *> m_watchers;
        Q_DISABLE_COPY_MOVE(WindowMouseFilter)
    };

    WindowMouseFilter::~WindowMouseFilter() = default;

    Q_APPLICATION_STATIC(WindowMouseFilter, windowMouseFilter)

    WindowChromeWatcher::WindowChromeWatcher(WindowChromePrivate *owner) : m_owner(owner) {
    }

    WindowChromeWatcher::~WindowChromeWatcher() {
        if (m_mouseTarget && windowMouseFilter.exists())
            windowMouseFilter->remove(m_mouseTarget, this);
    }

    void WindowChromeWatcher::observeMouseBeforeWindowFilters(QWindow *window) {
        Q_ASSERT(window && !m_mouseTarget);
        m_mouseTarget = window;
        windowMouseFilter->add(window, this);
    }

    bool WindowChromeWatcher::eventFilter(QObject *obj, QEvent *event) {
        if (obj == m_mouseTarget && isWindowMouseEvent(event->type()))
            return false;
        return dispatch(obj, event);
    }

    bool WindowChromeWatcher::dispatch(QObject *obj, QEvent *event) {
        const QPointer<QObject> receiver(obj);
        const QPointer<WindowChromeWatcher> self(this);
        const auto type = event->type();

        if (obj == m_owner->host()) {
            // QWidget can update the constraints of its QWindow without size limit signals.
            if (type == QEvent::Show || type == QEvent::Resize || type == QEvent::LayoutRequest) {
                m_owner->buttons.updateMaximizeButton();
                if (!self || !receiver) [[unlikely]]
                    return !receiver;
            }
            if (type == QEvent::WinIdChange) {
                m_owner->attachment.sync();
            } else if (type == QEvent::Show) {
                /*
                 * A widget receives its show event before its QWindow is shown, therefore the
                 * show event of the host precedes the native show for every kind of host.
                 */
                m_owner->attachment.ensureRequiredFlags();
            }
            if (!self || !receiver) [[unlikely]]
                return !receiver;
        }

        if (obj != m_owner->window())
            return false;

        if (type == QEvent::PlatformSurface) {
            const auto surfaceEvent = static_cast<QPlatformSurfaceEvent *>(event);
            /*
             * The backend detaches before the native window is destroyed. The flag remains set
             * until the native window is created again, because the handle of the platform window
             * still exists until QWindow::destroy() returns.
             */
            m_owner->attachment.surfaceChanged(surfaceEvent->surfaceEventType() ==
                                               QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed);
        }
        if (!self || !receiver) [[unlikely]]
            return !receiver;

        // Nested deliveries have independent hit tests, even for the same event address.
        Hit hit = {event, std::nullopt};
        const auto previous = std::exchange(m_hit, &hit);
        const auto restore = qScopeGuard([self, previous] {
            if (self)
                self->m_hit = previous;
        });
        const QPointer<ButtonInput> input(m_buttonInput.get());
        if (const auto backend = m_owner->backend()) {
            const bool filtered = backend->sharedDispatch(obj, event);
            if (filtered && input &&
                (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease) &&
                static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
                input->cancelPress();
            }
            if (filtered || !receiver)
                return true;
            if (!self) [[unlikely]]
                return false;
        }
        if (input && type >= QEvent::MouseButtonPress && type <= QEvent::MouseButtonDblClick)
            input->handle(static_cast<const QMouseEvent *>(event), *this);
        return !receiver;
    }

    WindowChrome::Role WindowChromeWatcher::mouseRole(const QMouseEvent *event) const {
        auto hit = m_hit;
        if (!hit || hit->event != event)
            return m_owner->roleAt(mouseEventScenePos(*event));
        if (!hit->role)
            hit->role = m_owner->roleAt(mouseEventScenePos(*event));
        return *hit->role;
    }

    void WindowChromeWatcher::setInputEnabled(bool enabled) {
        if (!enabled)
            m_buttonInput.reset();
        else if (!m_buttonInput)
            m_buttonInput = std::make_unique<ButtonInput>(m_owner->publicObject());
    }

    void WindowChromeWatcher::queueButtonClick(WindowChrome::Role role) {
        if (m_buttonInput)
            m_buttonInput->schedule(role, WindowChrome::Click);
    }

}

#include "windowchromewatcher.moc"
