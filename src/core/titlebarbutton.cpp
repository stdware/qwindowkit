/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "titlebarbutton_p.h"

#include <QtCore/QCoreApplication>

#include "windowchrome_p.h"

namespace QWK {

    bool TitleBarButton::hasButtonHint(Qt::WindowFlags windowFlags, Qt::WindowType hint) {
        /*
         * A window of the type Qt::Window without decoration hints receives the default
         * decorations of the platform, which include the maximize button. QWidget adds the default
         * hints to its flags, but QWindow keeps the flags as set, therefore a QQuickWindow has only
         * Qt::Window by default. The required flags of the backend, such as
         * Qt::FramelessWindowHint, are not decoration hints.
         */
        const Qt::WindowFlags decorationHints =
            Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowSystemMenuHint |
            Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint |
            Qt::WindowCloseButtonHint | Qt::WindowContextHelpButtonHint |
            Qt::WindowShadeButtonHint | Qt::WindowFullscreenButtonHint;
        const bool defaultDecorations =
            (windowFlags & Qt::WindowType_Mask) == Qt::Window && !(windowFlags & decorationHints);
        return windowFlags.testFlag(hint) ||
               (defaultDecorations &&
                (hint == Qt::WindowMinimizeButtonHint || hint == Qt::WindowMaximizeButtonHint ||
                 hint == Qt::WindowCloseButtonHint));
    }

    std::span<const TitleBarButton> TitleBarButton::all() {
        static constexpr TitleBarButton buttons[] = {
            {WindowChrome::WindowIcon, "qwk-icon-button",
             QT_TRANSLATE_NOOP("QWK::TitleBar", "Window menu")},
            {WindowChrome::Help, "qwk-help-button", QT_TRANSLATE_NOOP("QWK::TitleBar", "Help"),
             nullptr, Qt::WindowContextHelpButtonHint},
            {WindowChrome::StayOnTop, "qwk-stay-on-top-button",
             QT_TRANSLATE_NOOP("QWK::TitleBar", "Stay on top")},
            {WindowChrome::FullScreen, "qwk-full-screen-button",
             QT_TRANSLATE_NOOP("QWK::TitleBar", "Full screen"),
             QT_TRANSLATE_NOOP("QWK::TitleBar", "Exit full screen")},
            {WindowChrome::Minimize, "qwk-minimize-button",
             QT_TRANSLATE_NOOP("QWK::TitleBar", "Minimize"), nullptr, Qt::WindowMinimizeButtonHint},
            {WindowChrome::Maximize, "qwk-maximize-button",
             QT_TRANSLATE_NOOP("QWK::TitleBar", "Maximize"),
             QT_TRANSLATE_NOOP("QWK::TitleBar", "Restore"), Qt::WindowMaximizeButtonHint},
            {WindowChrome::Close, "qwk-close-button", QT_TRANSLATE_NOOP("QWK::TitleBar", "Close"),
             nullptr, Qt::WindowCloseButtonHint},
        };
        static_assert(buttons[0].role == WindowChrome::WindowIcon);
        return buttons;
    }

    bool TitleBarButton::usesNativeButtons(const WindowChrome *chrome) {
        return chrome && chrome->isEnabled() && chrome->isNativeButtonsVisible() &&
               WindowChromePrivate::get(chrome)->supports(WindowChrome::NativeButtons);
    }

    const TitleBarButton *TitleBarButton::find(WindowChrome::Role role) {
        for (const auto &button : all()) {
            if (button.role == role)
                return &button;
        }
        return nullptr;
    }

    QString TitleBarButton::accessibleName(bool checked) const {
        return QCoreApplication::translate("QWK::TitleBar",
                                           checked && checkedLabel ? checkedLabel : label);
    }

    bool TitleBarButton::isVisible(Visibility options) const {
        const auto [flags, stayOnTop, fullScreen] = options;
        if (role == WindowChrome::StayOnTop)
            return stayOnTop;
        if (role == WindowChrome::FullScreen)
            return fullScreen;
        return matchesDecoration(flags);
    }

    bool TitleBarButton::matchesDecoration(Qt::WindowFlags flags) const {
        return !hint || hasButtonHint(flags, *hint);
    }

    bool TitleBarButton::isChecked(State state) const {
        switch (role) {
            case WindowChrome::Maximize:
                return state.maximized;
            case WindowChrome::FullScreen:
                return state.fullScreen;
            case WindowChrome::StayOnTop:
                return state.stayOnTop;
            default:
                return false;
        }
    }

    bool TitleBarButton::isEnabled(bool chromeEnabled, bool maximizeEnabled) const {
        return chromeEnabled && (role != WindowChrome::Maximize || maximizeEnabled);
    }

}
