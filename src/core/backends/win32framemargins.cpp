/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32framemargins_p.h"

#include <QtCore/QRect>

#include <algorithm>

#include "platformbackend_p.h"
#include "win32dwmapi_p.h"
#include "qwkwindowsextra_p.h"
#include "win32frame_p.h"

namespace QWK {

    Win32FrameMargins::Win32FrameMargins(PlatformBackend *backend, Win32DwmApi &dwm)
        : m_backend(backend), m_dwm(dwm) {
    }

    Win32FrameMargins::~Win32FrameMargins() = default;

    void Win32FrameMargins::reset() {
        m_applied = {};
        ++m_revision;
        m_windows10BorderInactive = false;
    }

    /*
     * The backend and the revisions are checked before any member is read after the call, because
     * a synchronous Windows callback can delete the backend, which owns this object.
     */
    bool Win32FrameMargins::apply(const QMargins &margins) {
        const auto isCurrent = m_backend->attachmentGuard();
        const auto revision = m_revision;
        const bool applied = m_dwm.extendFrameMargins(margins);
        if (!isCurrent() || m_revision != revision)
            return false;
        if (applied) {
            m_applied = margins;
            ++m_revision;
        }
        return applied;
    }

    bool Win32FrameMargins::applyBase() {
        auto requested = baseFrameMargins();
        if (m_windows10BorderInactive) {
            const auto frame = windowFrameRect();
            /*
             * The inactive Windows 10 border requires the frame to be extended over the whole title
             * bar, because a transparent seam appears otherwise. The other edges of the application
             * and a larger top extension are preserved, and the temporary correction is not stored.
             */
            requested.setTop(std::max<int>(requested.top(), -frame.top()));
        }
        return apply(requested);
    }

    QRect Win32FrameMargins::windowFrameRect() const {
        if (!m_backend->windowId())
            return {};
        RECT frame = {};
        auto hwnd = reinterpret_cast<HWND>(m_backend->windowId());
        // According to MSDN, WS_OVERLAPPED is not allowed for AdjustWindowRect.
        auto style = static_cast<DWORD>(::GetWindowLongPtrW(hwnd, GWL_STYLE) & ~WS_OVERLAPPED);
        auto exStyle = static_cast<DWORD>(::GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
        const DynamicApis &apis = DynamicApis::instance();
        if (apis.pAdjustWindowRectExForDpi) {
            apis.pAdjustWindowRectExForDpi(&frame, style, FALSE, exStyle, dpiForWindow(hwnd));
        } else {
            ::AdjustWindowRectEx(&frame, style, FALSE, exStyle);
        }
        return rect2qrect(frame);
    }

    QMargins Win32FrameMargins::baseFrameMargins() const {
        /*
         * Without the system border, the window loses its shadow unless the frame is extended by
         * at least 1 pixel. The painted Windows 10 border requires the top frame to be extended
         * into the client area.
         * https://github.com/microsoft/terminal/blob/71a6f26e6ece656084e87de1a528c4a8072eeabd/src/cascadia/WindowsTerminal/NonClientIslandWindow.cpp#L940
         */
        if (!isSystemBorderEnabled())
            return {1, 1, 1, 1};
        if (m_windows10BorderPainted)
            return {0, 1, 0, 0};
        return {};
    }

}
