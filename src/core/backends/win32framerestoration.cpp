/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32framerestoration_p.h"

#include <QtCore/QTimer>

#include <cstdlib>

#include "qwkwindowsextra_p.h"
#include "platformbackend_p.h"

namespace QWK {

    /**
     * @brief Returns whether a frame rectangle after a recreation of the window differs from the
     *        expected rectangle only by the downward drift that Windows applies.
     *
     * The drift moves the window down by the height of the system title bar, on Windows 11 plus the
     * frame border, within 2 pixels. The horizontal position differs by at most 1 pixel, and the
     * width and the height by at most 2 pixels.
     */
    [[nodiscard]] static bool isLikelyFrameDriftAfterWinIdChange(HWND hwnd,
                                                                 const RECT &expectedFrameRect,
                                                                 const RECT &candidateFrameRect) {
        const int dx = candidateFrameRect.left - expectedFrameRect.left;
        const int dy = candidateFrameRect.top - expectedFrameRect.top;
        const int dw = RECT_WIDTH(candidateFrameRect) - RECT_WIDTH(expectedFrameRect);
        const int dh = RECT_HEIGHT(candidateFrameRect) - RECT_HEIGHT(expectedFrameRect);
        const int expectedDrift =
            titleBarHeight(hwnd) +
            (isWindowsBuildOrGreater(WindowsBuild::Win11) ? windowFrameBorderThickness(hwnd) : 0);

        return std::abs(dx) <= 1 && std::abs(dw) <= 2 && std::abs(dh) <= 2 && dy > 0 &&
               std::abs(dy - expectedDrift) <= 2;
    }

    Win32FrameRestoration::Win32FrameRestoration(PlatformBackend *backend) : m_backend(backend) {
    }

    Win32FrameRestoration::~Win32FrameRestoration() = default;

    void Win32FrameRestoration::recordPreviousFrame(HWND previous) {
        if (!m_restoringFrameRectAfterWinIdChange && isValidWindow(previous) &&
            isWindowNoState(previous)) {
            m_hasFrameRectBeforeWinIdChange =
                ::GetWindowRect(previous, &m_frameRectBeforeWinIdChange) != FALSE;
        }
    }

    void Win32FrameRestoration::forgetIfReleased() {
        QTimer::singleShot(0, m_backend, [this]() {
            if (!m_backend->windowId()) {
                m_hasFrameRectBeforeWinIdChange = false;
                m_hasPendingFrameRectAfterWinIdChange = false;
            }
        });
    }

    void Win32FrameRestoration::scheduleRestoration(WId winId) {
        if (!m_hasFrameRectBeforeWinIdChange || m_restoringFrameRectAfterWinIdChange) {
            return;
        }
        m_pendingFrameRectAfterWinIdChange = m_frameRectBeforeWinIdChange;
        m_hasPendingFrameRectAfterWinIdChange = true;
        const RECT expectedFrameRect = m_pendingFrameRectAfterWinIdChange;
        m_hasFrameRectBeforeWinIdChange = false;
        const quint64 serial = ++m_restorationSerial;

        QTimer::singleShot(0, m_backend, [this, winId, expectedFrameRect, serial]() {
            if (m_backend->windowId() != winId || !m_backend->window()) {
                /*
                 * A later recreation schedules its own restoration, which owns the pending rect.
                 * Without a later restoration, the rect would correct every later move.
                 */
                if (serial == m_restorationSerial)
                    m_hasPendingFrameRectAfterWinIdChange = false;
                return;
            }

            const auto hWnd = reinterpret_cast<HWND>(m_backend->windowId());
            if (!isValidWindow(hWnd) || !isWindowNoState(hWnd)) {
                m_hasPendingFrameRectAfterWinIdChange = false;
                return;
            }

            RECT currentFrameRect = {};
            if (!::GetWindowRect(hWnd, &currentFrameRect)) {
                m_hasPendingFrameRectAfterWinIdChange = false;
                return;
            }

            if (!isLikelyFrameDriftAfterWinIdChange(hWnd, expectedFrameRect, currentFrameRect)) {
                m_hasPendingFrameRectAfterWinIdChange = false;
                return;
            }

            // The move sends messages to Qt, whose handlers can destroy the backend.
            const QPointer<PlatformBackend> backend(m_backend);
            m_restoringFrameRectAfterWinIdChange = true;
            ::SetWindowPos(hWnd, nullptr, expectedFrameRect.left, expectedFrameRect.top, 0, 0,
                           SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
            if (!backend) [[unlikely]]
                return;
            m_restoringFrameRectAfterWinIdChange = false;
            m_hasPendingFrameRectAfterWinIdChange = false;
        });
    }

    void Win32FrameRestoration::correctMove(HWND hWnd, WINDOWPOS *pos) const {
        if (!m_hasPendingFrameRectAfterWinIdChange || m_restoringFrameRectAfterWinIdChange) {
            return;
        }
        if (!pos || (pos->flags & SWP_NOMOVE)) {
            return;
        }
        RECT candidateFrameRect = {};
        candidateFrameRect.left = pos->x;
        candidateFrameRect.top = pos->y;
        if (pos->flags & SWP_NOSIZE) {
            RECT currentFrameRect = {};
            if (::GetWindowRect(hWnd, &currentFrameRect)) {
                candidateFrameRect.right = candidateFrameRect.left + RECT_WIDTH(currentFrameRect);
                candidateFrameRect.bottom = candidateFrameRect.top + RECT_HEIGHT(currentFrameRect);
            }
        } else {
            candidateFrameRect.right = candidateFrameRect.left + pos->cx;
            candidateFrameRect.bottom = candidateFrameRect.top + pos->cy;
        }

        if (candidateFrameRect.right > candidateFrameRect.left &&
            candidateFrameRect.bottom > candidateFrameRect.top &&
            isLikelyFrameDriftAfterWinIdChange(hWnd, m_pendingFrameRectAfterWinIdChange,
                                               candidateFrameRect)) {
            pos->x = m_pendingFrameRectAfterWinIdChange.left;
            pos->y = m_pendingFrameRectAfterWinIdChange.top;
        }
    }

}
