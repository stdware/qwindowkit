/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtGui/qwindowdefs.h>

#include <QWKCore/private/qwkwindows_p.h>
#include <QWKCore/qwkglobal.h>

namespace QWK {

    class PlatformBackend;

    /*
     * Position of the frame of one window across a recreation of its HWND by Qt, while the QWindow
     * stays alive. The last stable frame rectangle of the previous HWND is kept, so that the
     * recreation does not apply an outdated offset between the client area and the frame: a move
     * of the new HWND that matches the drift of the title bar is corrected while it happens, and
     * the frame is moved back after the creation if the drift remains.
     */
    class Win32FrameRestoration final {
    public:
        explicit Win32FrameRestoration(PlatformBackend *backend);
        ~Win32FrameRestoration();

        // Records the frame of the previous HWND if the window has no state.
        void recordPreviousFrame(HWND previous);

        // Forgets the recorded frame if the window still has no HWND when the event loop runs.
        void forgetIfReleased();

        // Restores the recorded frame for the new HWND when the event loop runs.
        void scheduleRestoration(WId winId);

        // Corrects a move of the new HWND that WM_WINDOWPOSCHANGING reports.
        void correctMove(HWND hWnd, WINDOWPOS *pos) const;

    private:
        PlatformBackend *const m_backend;

        RECT m_frameRectBeforeWinIdChange = {};
        bool m_hasFrameRectBeforeWinIdChange = false;
        RECT m_pendingFrameRectAfterWinIdChange = {};
        bool m_hasPendingFrameRectAfterWinIdChange = false;
        bool m_restoringFrameRectAfterWinIdChange = false;
        // Counts the scheduled restorations, so that only the latest one clears the pending rect.
        quint64 m_restorationSerial = 0;

        Q_DISABLE_COPY_MOVE(Win32FrameRestoration)
    };

}
