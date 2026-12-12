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

// Queries and drawing of one native window.

#include <limits>

#include "qwkwindowsconversions_p.h"
#include "qwkwindowssystem_p.h"

// The header must not be included in headers other than the Windows helpers of shared/.

namespace QWK {

    /*
     * Takes only a native handle, so that the Qt Quick render thread never requires a QWindow or
     * a backend.
     */
    inline void drawWindows10BorderNative(HWND hwnd) {
        if (!hwnd)
            return;
        HDC hdc = ::GetDC(hwnd);
        if (!hdc)
            return;
        RECT clientRect = {};
        if (::GetClientRect(hwnd, &clientRect)) {
            RECT borderRect = {0, 0, RECT_WIDTH(clientRect), 1};
            ::FillRect(hdc, &borderRect, reinterpret_cast<HBRUSH>(::GetStockObject(BLACK_BRUSH)));
        }
        ::ReleaseDC(hwnd, hdc);
    }

    /** @brief Returns the dark frame attribute for both read and write operations. */
    [[nodiscard]] inline DWORD darkFrameAttribute() {
        return isWindowsBuildOrGreater(WindowsBuild::Win10_20H1) ? kDwmDarkMode
                                                                 : kDwmDarkModeBefore20H1;
    }

    [[nodiscard]] inline bool isDarkWindowFrameEnabled(HWND hwnd) {
        Q_ASSERT(hwnd);
        BOOL enabled = FALSE;
        const DynamicApis &apis = DynamicApis::instance();
        const auto attr = darkFrameAttribute();
        return apis.pDwmGetWindowAttribute &&
               SUCCEEDED(apis.pDwmGetWindowAttribute(hwnd, attr, &enabled, sizeof(enabled))) &&
               enabled;
    }

    [[nodiscard]] inline quint32 dpiForWindow(HWND hwnd) {
        Q_ASSERT(hwnd);
        const DynamicApis &apis = DynamicApis::instance();
        if (apis.pGetDpiForWindow) { // Win10
            const UINT dpi = apis.pGetDpiForWindow(hwnd);
            if (dpi != 0)
                return dpi;
        }
        if (apis.pGetDpiForMonitor) { // Win8.1
            HMONITOR monitor = ::MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
            UINT dpiX = 0;
            UINT dpiY = 0;
            const HRESULT hr = apis.pGetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dpiX, &dpiY);
            if (SUCCEEDED(hr) && dpiX != 0)
                return dpiX;
        }
        return systemDpi(); // Win2K, or a failed modern API call
    }

    [[nodiscard]] inline int windowFrameBorderThickness(HWND hwnd) {
        Q_ASSERT(hwnd);
        const DynamicApis &apis = DynamicApis::instance();
        if (isWindowsBuildOrGreater(WindowsBuild::Win11)) {
            UINT result = 0;
            if (apis.pDwmGetWindowAttribute &&
                SUCCEEDED(apis.pDwmGetWindowAttribute(hwnd, kDwmVisibleFrameBorderThickness,
                                                      &result, sizeof(result))) &&
                result <= static_cast<UINT>((std::numeric_limits<int>::max)())) {
                return static_cast<int>(result);
            }
        }
        const quint32 dpi = dpiForWindow(hwnd);
        // The thickness is 1 pixel at 96 DPI.
        return systemMetricsForDpi(SM_CXBORDER, dpi);
    }

    [[nodiscard]] inline int resizeBorderThickness(HWND hwnd) {
        Q_ASSERT(hwnd);
        const quint32 dpi = dpiForWindow(hwnd);
        /*
         * At 96 DPI, SM_CXSIZEFRAME and SM_CXPADDEDBORDER are 4 pixels each, and the result is 8
         * pixels on every version from Windows 7 to Windows 11.
         */
        return systemMetricsForDpi(SM_CXSIZEFRAME, dpi) +
               systemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
    }

    [[nodiscard]] inline int titleBarHeight(HWND hwnd) {
        Q_ASSERT(hwnd);
        const quint32 dpi = dpiForWindow(hwnd);
        /*
         * At 96 DPI, SM_CYCAPTION is 23 pixels, and the result is 31 pixels. The design guidelines
         * of Microsoft specify a title bar height of 32 pixels. The cause of the difference is
         * unknown.
         */
        return systemMetricsForDpi(SM_CYCAPTION, dpi) + systemMetricsForDpi(SM_CYSIZEFRAME, dpi) +
               systemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
    }

    [[nodiscard]] inline MONITORINFOEXW monitorForWindow(HWND hwnd) {
        Q_ASSERT(hwnd);
        // MONITOR_DEFAULTTONEAREST finds the monitor also if the window is minimized.
        HMONITOR monitor = ::MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFOEXW monitorInfo = {};
        monitorInfo.cbSize = sizeof(monitorInfo);
        if (!monitor || !::GetMonitorInfoW(monitor, &monitorInfo))
            return {};
        return monitorInfo;
    }

    [[nodiscard]] inline bool isFullScreen(HWND hwnd) {
        Q_ASSERT(hwnd);
        RECT windowRect = {};
        if (!::GetWindowRect(hwnd, &windowRect) || ::IsRectEmpty(&windowRect))
            return false;
        // Compare to the full area of the screen, not the work area.
        return (windowRect == monitorForWindow(hwnd).rcMonitor);
    }

    [[nodiscard]] inline bool isWindowNoState(HWND hwnd) {
        Q_ASSERT(hwnd);
        if (isFullScreen(hwnd)) {
            return false;
        }
        const auto style = static_cast<DWORD>(::GetWindowLongPtrW(hwnd, GWL_STYLE));
        return (!(style & (WS_MINIMIZE | WS_MAXIMIZE)));
    }

    /**
     * @brief Returns whether a window exists, is enabled, has a non-empty frame
     *        and is a top-level window.
     */
    [[nodiscard]] inline bool isValidWindow(HWND hWnd) {
        Q_ASSERT(hWnd);
        if (!::IsWindow(hWnd)) {
            return false;
        }
        const LONG_PTR styles = ::GetWindowLongPtrW(hWnd, GWL_STYLE);
        if (styles & WS_DISABLED) {
            return false;
        }
        RECT rect = {};
        if (!::GetWindowRect(hWnd, &rect)) {
            return false;
        }
        if ((rect.left >= rect.right) || (rect.top >= rect.bottom)) {
            return false;
        }
        return ::GetAncestor(hWnd, GA_ROOT) == hWnd;
    }

}
