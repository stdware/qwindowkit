/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QEvent>
#include <QtCore/QPointer>
#include <QtGui/QWindow>

#include <QWKCore/private/platformbackend_p.h>
#include <QWKCore/private/qwkglobal_p.h>
#include <QWKCore/private/qwkwindows_p.h>
#include <QWKCore/private/windows10border_p.h>

namespace QWK {

    /**
     * @brief Base of the module components that paint the top border of a window on Windows 10.
     *
     * Removing the title bar on Windows 10 also removes the top border of the native frame. A
     * module paints the border in its own paint pipeline, because the painting must follow the
     * flush of Qt. The handler receives the native messages and the window events of the backend
     * and keeps the frame margins in the activation state of the window. A derived class places
     * and paints the border in updateGeometry().
     */
    class QWK_CORE_EXPORT Windows10BorderHandler : public NativeEventFilter,
                                                   public SharedEventFilter {
    public:
        Windows10BorderHandler(PlatformBackend *backend, Windows10Border *border, QObject *owner);
        ~Windows10BorderHandler() override;

        /** @brief Returns the border interface if the backend requires a painted border. */
        [[nodiscard]] static Windows10Border *requiredBorder(PlatformBackend *backend);

        /** @brief Returns whether the window is neither minimized, maximized nor full screen. */
        [[nodiscard]] bool isNormalWindow() const;

        /** @brief Places the painted border, and updates its color and its visibility. */
        virtual void updateGeometry() = 0;

        /** @brief Returns whether the window is active. */
        [[nodiscard]] virtual bool isWindowActive() const;

    protected:
        bool nativeEventFilter(const QByteArray &eventType, void *message,
                               qintptr *result) override;
        bool sharedEventFilter(QObject *obj, QEvent *event) override;

        PlatformBackend *const backend;
        Windows10Border *const border;
        QPointer<QObject> owner;

    private:
        Q_DISABLE_COPY_MOVE(Windows10BorderHandler)
    };
}
