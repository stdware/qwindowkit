// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
// SPDX-License-Identifier: Apache-2.0

#include "windowagentbase.h"
#include "windowagentbase_p.h"

#include <QWKCore/qwkconfig.h>

#include "qwkglobal_p.h"

#if defined(Q_OS_WINDOWS)
#  include "win32windowcontext_p.h"
#elif defined(Q_OS_MAC)
#  include "cocoawindowcontext_p.h"
#elif defined(Q_OS_LINUX) && QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#  include "qwindowkit_linux.h"
#  include "linuxwaylandcontext_p.h"
#  include "linuxx11context_p.h"
#endif
#include "qtwindowcontext_p.h"

Q_LOGGING_CATEGORY(qWindowKitLog, "qwindowkit")

namespace QWK {

    /*!
        \namespace QWK
        \brief QWindowKit namespace
    */

    /*!
        \class WindowAgentBase
        \brief WindowAgentBase is the base class of the specifiy window agent for QtWidgets and
        QtQuick.

        It processes some system events to remove the window's default title bar, and provides some
        shared methods for derived classes to call.
    */

    WindowAgentBasePrivate::WindowContextFactoryMethod
        WindowAgentBasePrivate::windowContextFactoryMethod = nullptr;

    WindowAgentBasePrivate::WindowAgentBasePrivate() = default;

    WindowAgentBasePrivate::~WindowAgentBasePrivate() = default;

    void WindowAgentBasePrivate::init() {
    }

    AbstractWindowContext *WindowAgentBasePrivate::createContext() const {
        if (windowContextFactoryMethod) {
            return windowContextFactoryMethod();
        }
#if QWINDOWKIT_CONFIG(FORCE_QT_WINDOW_CONTEXT)
        return new QtWindowContext();
#else
#  if defined(Q_OS_WINDOWS)
        return new Win32WindowContext();
#  elif defined(Q_OS_MAC)
        return new CocoaWindowContext();
#  elif defined(Q_OS_LINUX) && QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        if (Private::isWaylandPlatform() && Private::waylandAPI().isValid()) {
            return new LinuxWaylandContext();
        }
        if (Private::isX11Platform() && Private::x11API().isValid()) {
            return new LinuxX11Context();
        }
#  endif
        // Final fallback, no native features.
        return new QtWindowContext();
#endif
    }

    void WindowAgentBasePrivate::setup(QObject *host, WindowItemDelegate *delegate) {
        auto ctx = createContext();
        ctx->setup(host, delegate);
        context.reset(ctx);
    }

    WindowAgentBasePrivate::SystemButtonList WindowAgentBasePrivate::systemButtons() const {
        SystemButtonList result;
        for (int i = WindowAgentBase::WindowIcon; i <= WindowAgentBase::Close; ++i) {
            const auto role = static_cast<WindowAgentBase::SystemButton>(i);
            if (auto button = context->systemButton(role)) {
                result.append({role, button});
            }
        }
        return result;
    }

    bool WindowAgentBasePrivate::replaceTitleBar(QObject *item) {
        const auto cleared = systemButtons();
        if (!context->setTitleBar(item)) {
            return false;
        }

        QObject::disconnect(titleBarDestroyedConnection);
        titleBarDestroyedConnection = {};
        if (item) {
            titleBarDestroyedConnection = QObject::connect(item, &QObject::destroyed, q_ptr,
                                                           [this] { handleTitleBarDestroyed(); });
        }

        notifyTitleBarReplaced(item, cleared);
        return true;
    }

    // The title bar is destroyed while this function runs. Its derived part, such as the QWidget
    // or the QQuickItem, is already destroyed at this point, so only the QObject-level state and
    // the pointers stored in the context are accessed.
    void WindowAgentBasePrivate::handleTitleBarDestroyed() {
        titleBarDestroyedConnection = {};
        const auto cleared = systemButtons();
        context->setTitleBar(nullptr);
        notifyTitleBarDestroyed(cleared);
    }

    /*!
        Destructor.
    */
    WindowAgentBase::~WindowAgentBase() = default;

    /*!
        Returns the window attribute value.

        \sa setWindowAttribute()
    */
    QVariant WindowAgentBase::windowAttribute(const QString &key) const {
        Q_D(const WindowAgentBase);
        return d->context->windowAttribute(key);
    }

    /*!
        Sets the platform-related attribute for the window. Available attributes:

        On Windows,
            \li \c no-system-menu: Specify a boolean value to disable the system menu.
            \li \c dwm-blur: Specify a boolean value to enable or disable dwm blur effect, this
                   attribute is available on Windows 10 or later.
            \li \c dark-mode: Specify a boolean value to enable or disable the dark mode, it is
                   enabled by default on Windows 10 if the system borders config is enabled. This
                   attribute is available on Windows 10 or later. It configures the native Windows
                   appearance and does not synchronize the theme used by Qt controls. Applications
                   should set QStyleHints::setColorScheme() separately on Qt 6.8 or later when
                   switching their application theme, and use QStyleHints::unsetColorScheme() to
                   follow the system again. These APIs affect the entire application;
                   QStyleHints::colorScheme() is available for reading since Qt 6.5.
            \li \c acrylic-material: Specify a boolean value to enable or disable acrylic material,
                   this attribute is only available on Windows 11.
            \li \c mica: Specify a boolean value to enable or disable mica material,
                   this attribute is only available on Windows 11.
            \li \c mica-alt: Specify a boolean value to enable or disable mica-alt material,
                   this attribute is only available on Windows 11.
            \li \c dwm-border-color: Specifies the color of the window border,
                   this attribute is only available on Windows 11.
            \li \c extra-margins: Specify a margin value to change the \c dwm extended area
                   geometry, you shouldn't change this attribute because it may break the
                   internal state.
            \li \c border-thickness: Returns the system border thickness. (Readonly)
            \li \c title-bar-height: Returns the system title bar height, some system features may
                   be related to this property so that it is recommended to set the custom title bar
                   height to this value. (Readonly)

        On macOS,
            \li \c no-system-buttons: Specify a boolean value to set the system buttons'
                   visibility.
            \li \c blur-effect: You can specify a string value, "dark" to enable dark mode, "light"
                   to set enable mode, "none" to disable. You can also specify a boolean value,
                   \c true to enable current theme mode, \c false to disable.
            \li \c glass-effect: Specify a string value, "regular" or "clear" to enable the
                   Liquid Glass effect, "none" to disable. You can also specify a boolean value,
                   \c true to enable regular glass, \c false to disable. This attribute is only
                   available on macOS 26 and later; enabling it returns \c false when unavailable.
            \li \c glass-corner-radius: Specify a real value to set the Liquid Glass corner radius.
                   This attribute is only available on macOS 26 and later.
            \li \c glass-tint-color: Specify a \c QColor to set the Liquid Glass tint color, or
                   an invalid value to clear the tint. This attribute is only available on macOS
                   26 and later.
            \li \c title-bar-height: Returns the system title bar height, the system button display
                   area will be limited to this height. (Readonly)
    */
    bool WindowAgentBase::setWindowAttribute(const QString &key, const QVariant &attribute) {
        Q_D(WindowAgentBase);
        return d->context->setWindowAttribute(key, attribute);
    }

    /*!
        Shows the system menu, it's only implemented on Windows.
    */
    void WindowAgentBase::showSystemMenu(const QPoint &pos) {
        Q_D(WindowAgentBase);
        d->context->showSystemMenu(pos);
    }

    /*!
        Makes the window show in center of the current screen.
    */
    void WindowAgentBase::centralize() {
        Q_D(WindowAgentBase);
        d->context->virtual_hook(AbstractWindowContext::CentralizeHook, nullptr);
    }

    /*!
        Brings the window to top.
    */
    void WindowAgentBase::raise() {
        Q_D(WindowAgentBase);
        d->context->virtual_hook(AbstractWindowContext::RaiseWindowHook, nullptr);
    }

    /*!
        \internal
    */
    WindowAgentBase::WindowAgentBase(WindowAgentBasePrivate &d, QObject *parent)
        : QObject(parent), d_ptr(&d) {
        d.q_ptr = this;

        d.init();
    }

}
