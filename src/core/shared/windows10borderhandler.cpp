/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "windows10borderhandler_p.h"

namespace QWK {

    Windows10BorderHandler::Windows10BorderHandler(PlatformBackend *backend,
                                                   Windows10Border *border, QObject *owner)
        : backend(backend), border(border), owner(owner) {
        backend->installNativeEventFilter(this);
        backend->installSharedEventFilter(this);
        border->setWindows10BorderPainted(true);
        QObject::connect(backend, &PlatformBackend::windowIdChanged, owner, [this](WId winId) {
            if (!winId)
                return;
            const QPointer<QObject> guard(this->owner);
            this->border->setWindows10BorderActive(isWindowActive());
            if (guard)
                updateGeometry();
        });
    }

    Windows10BorderHandler::~Windows10BorderHandler() {
        border->setWindows10BorderPainted(false);
    }

    bool Windows10BorderHandler::isNormalWindow() const {
        const auto window = backend->window();
        return window && !(window->windowStates() &
                           (Qt::WindowMinimized | Qt::WindowMaximized | Qt::WindowFullScreen));
    }

    Windows10Border *Windows10BorderHandler::requiredBorder(PlatformBackend *backend) {
        const auto border = qobject_cast<Windows10Border *>(backend);
        return border && border->isWindows10BorderNeeded() ? border : nullptr;
    }

    bool Windows10BorderHandler::isWindowActive() const {
        const auto window = backend->window();
        return window && window->isActive();
    }

    bool Windows10BorderHandler::nativeEventFilter([[maybe_unused]] const QByteArray &eventType,
                                                   void *message,
                                                   [[maybe_unused]] qintptr *result) {
        const auto msg = static_cast<const MSG *>(message);
        if (!msg)
            return false;
        switch (msg->message) {
            case WM_DPICHANGED: {
                const QPointer<QObject> guard(owner);
                updateGeometry();
                if (guard)
                    this->border->setWindows10BorderActive(isWindowActive());
                break;
            }

            case WM_ACTIVATE: {
                border->setWindows10BorderActive(LOWORD(msg->wParam) != WA_INACTIVE);
                break;
            }

            default:
                if (isFrameColorChange(msg->message) ||
                    (msg->message == WM_SETTINGCHANGE &&
                     isImmersiveColorSetChange(msg->wParam, msg->lParam)))
                    updateGeometry();
                break;
        }
        return false;
    }

    bool Windows10BorderHandler::sharedEventFilter([[maybe_unused]] QObject *obj, QEvent *event) {
        if (event->type() == QEvent::WindowStateChange || event->type() == QEvent::PlatformSurface)
            updateGeometry();
        return false;
    }
}
