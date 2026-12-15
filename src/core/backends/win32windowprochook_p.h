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

#include <QtCore/QPointer>
#include <QtGui/QWindow>

#include <QWKCore/private/qwkwindows_p.h>
#include <QWKCore/private/win32backend_p.h>

#include <memory>

namespace QWK {

    struct ManagedWindow;

    /*
     * Replacement of the window procedure of the HWNDs that window backends manage. The hooked
     * procedure passes every message to the backend before Qt receives it, and a global native
     * event filter completes the handling of WM_NCCALCSIZE after Qt has read the message. A
     * managed window is the registration of one HWND with the backend that receives its messages.
     */
    class QWK_CORE_EXPORT Win32WindowProcHook final {
    public:
        /*
         * Replaces the window procedure of hWnd, so that backend receives its messages. Returns
         * true if the messages of hWnd reach backend. Returns false, with a warning, if hWnd
         * belongs to another backend or is being destroyed, or if the replacement fails.
         */
        static bool install(HWND hWnd, Win32Backend *backend);

        /*
         * Removes the registration of hWnd for backend, and restores the previous window procedure
         * if no later subclass has replaced the hooked procedure. Has no effect if hWnd is
         * registered for another backend.
         */
        static void uninstall(HWND hWnd, Win32Backend *backend);

    private:
        Win32WindowProcHook() = delete;
        Q_DISABLE_COPY_MOVE(Win32WindowProcHook)
    };

    /*
     * A native call can run a nested event loop. A live QObject is therefore insufficient, because
     * its HWND can have been destroyed or recreated, or its registration replaced.
     */
    class ManagedWindowGuard final {
    public:
        ManagedWindowGuard(PlatformBackend *backend, HWND hwnd);
        ~ManagedWindowGuard();

        // Returns whether the backend still manages the same HWND under the same registration.
        [[nodiscard]] bool isCurrent() const;

    private:
        QPointer<PlatformBackend> backend;
        QPointer<QWindow> window;
        HWND hwnd;
        quint64 generation;
        std::shared_ptr<ManagedWindow> entry;

        Q_DISABLE_COPY_MOVE(ManagedWindowGuard)
    };

}
