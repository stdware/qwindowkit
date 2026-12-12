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

#include <QtGui/QColor>

#include <optional>

#include <QWKCore/qwkconfig.h>
#include <QWKCore/private/platformbackend_p.h>
#include <QWKCore/private/qwkwindows_p.h>
#include <QWKCore/private/win32framemargins_p.h>
#include <QWKCore/private/win32framerestoration_p.h>
#include <QWKCore/private/win32windoweffects_p.h>
#include <QWKCore/private/windows10border_p.h>

#include <QWKCore/private/win32dwmapi_p.h>
namespace QWK {
    /**
     * @brief Returns whether the window keeps the left, right and bottom frame of the system.
     *
     * The function is not constexpr, because MSVC reports a condition on a constant expression
     * with warning C4127 at level 4, which the build treats as an error.
     */
    [[nodiscard]] static inline bool isSystemBorderEnabled() {
        return QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS);
    }

    /** @brief Returns whether a window is maximized. */
    [[nodiscard]] static inline bool isMaximized(HWND hwnd) {
        Q_ASSERT(hwnd);
        return ::IsZoomed(hwnd);
    }

    /** @brief Part of the window that a hit test result denotes. */
    enum class WindowPart : quint8 {
        Outside,
        ClientArea,
        ChromeButton,
        ResizeBorder,
        FixedBorder,
        TitleBar,
    };

    /** @brief Native frame colors, corner preferences and outline visibility. */
    class Win32FrameAppearance final {
    public:
        Win32FrameAppearance(PlatformBackend *backend, Win32DwmApi &dwm)
            : m_backend(backend), m_dwm(dwm) {
        }
        ~Win32FrameAppearance();
        void reset() {
            m_appliedCorners = WindowChrome::DefaultCorners;
            m_outlineHidden = false;
        }
        [[nodiscard]] bool outlineHidden() const {
            return m_outlineHidden;
        }
        [[nodiscard]] QColor windows10BorderColor() const;
        void drawWindows10BorderNative();
        [[nodiscard]] qreal drawnBorderRadius() const;
        void setDrawnBorderVisible(bool visible);
        /**
         * @brief Writes the dark frame of DWM again if the window has it.
         *
         * After a change of the accent color, Windows draws the frame as if the dark frame were
         * disabled, until the attribute is written again. The function does not decide whether
         * the frame is dark, because Qt decides that from the color scheme, the palette and the
         * flags of the window.
         */
        void reapplyDarkFrame();

        /** @brief Applies the border color of the settings, or the color of the system. */
        bool applyBorderColor(const QColor &color);

        /** @brief Applies the corner preference to the current HWND on Windows 11. */
        void applyWindowCornerPreference(WindowChrome::CornerPreference preference);

    private:
        PlatformBackend *const m_backend;
        Win32DwmApi &m_dwm;
        WindowChrome::CornerPreference m_appliedCorners = WindowChrome::DefaultCorners;
        bool m_outlineHidden = false;

        Q_DISABLE_COPY_MOVE(Win32FrameAppearance)
    };

    /** @brief System menu invocation and icon click state of one attachment. */
    class Win32SystemMenu final {
    public:
        explicit Win32SystemMenu(PlatformBackend *backend) : m_backend(backend) {
        }
        ~Win32SystemMenu();
        void reset() {
            iconButtonClickTime = 0;
            iconButtonClickLevel = 0;
        }
        [[nodiscard]] bool idle() const {
            return !iconButtonClickTime && !iconButtonClickLevel;
        }
        void show(const QPoint &pos);
        static void updateTheme();
        bool handle(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);
        void iconPress(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);

    private:
        PlatformBackend *const m_backend;
        // State of the emulation of the native icon button
        uint64_t iconButtonClickTime = 0;
        int iconButtonClickLevel = 0;

        Q_DISABLE_COPY_MOVE(Win32SystemMenu)
    };

    /** @brief Non-client input forwarding and hit history of one attachment. */
    class Win32CaptionInput final {
    public:
        Win32CaptionInput(PlatformBackend *backend, Win32SystemMenu &menu)
            : m_backend(backend), m_menu(menu) {
        }
        ~Win32CaptionInput();
        void reset() {
            recordHit(HTNOWHERE);
            mouseLeaveBlocked = false;
        }
        void recordHit(int code);
        /*
         * Handles the mouse messages of the system buttons. The Snap Layout of Windows 11 requires
         * that the maximize button reports HTMAXBUTTON to the system, while Qt must still receive
         * the mouse input of every system button. The handler therefore intercepts the non-client
         * mouse messages over the buttons and forwards them to Qt as client messages. The handling
         * is separate from the other message handlers because of its size.
         */

        bool handle(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);
        /**
         * @brief Returns the role at a native client point, or an empty result if the callback
         *        replaced the attachment.
         *
         * The role is the effective role of the window chrome, except that WindowIcon with a
         * button handler is Interactive. HTSYSMENU would let the system handle the clicks on the
         * icon, and the input of Qt reaches the handler only through the window chrome.
         */
        [[nodiscard]] static std::optional<WindowChrome::Role>
            hitTestRoleAt(PlatformBackend *backend, QPoint nativePos);

        void setLeaveState(WindowPart part, bool blocked) {
            lastHitTestResult = part;
            mouseLeaveBlocked = blocked;
        }

    private:
        PlatformBackend *const m_backend;
        Win32SystemMenu &m_menu;
        /*
         * The last hit test result, which the handling of WM_MOUSEMOVE and WM_NCMOUSELEAVE
         * requires.
         */
        WindowPart lastHitTestResult = WindowPart::Outside;
        int lastHitTestResultRaw = HTNOWHERE;

        /*
         * Whether the last mouse leave message was blocked, which the filtering of superfluous
         * WM_MOUSELEAVE messages requires.
         */
        bool mouseLeaveBlocked = false;

        Q_DISABLE_COPY_MOVE(Win32CaptionInput)
    };

    /** @brief Native frame geometry and hit testing. */
    class Win32NonClientFrame final {
    public:
        Win32NonClientFrame(PlatformBackend *backend, Win32CaptionInput &input)
            : m_backend(backend), m_input(input) {
        }
        ~Win32NonClientFrame();
        bool handle(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);
        bool calculateSize(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);

    private:
        PlatformBackend *const m_backend;
        Win32CaptionInput &m_input;
        Q_DISABLE_COPY_MOVE(Win32NonClientFrame)
    };
}
