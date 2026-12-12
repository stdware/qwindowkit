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

// Declarations of the undocumented and the dynamically resolved functions of Windows.

#include <QWKCore/private/qwkwindows_p.h>

// The header must not be included in headers other than the Windows helpers of shared/.

// Use the SDK types for the dynamically resolved DPI and DWM functions. Local definitions
// of MONITOR_DPI_TYPE and MARGINS conflict with the SDK in a shared translation unit.
#include <dwmapi.h>
#include <shellscalingapi.h>

extern "C" {
UINT WINAPI GetDpiForWindow(HWND);
BOOL WINAPI IsWindowArranged(HWND);
UINT WINAPI GetDpiForSystem();
int WINAPI GetSystemMetricsForDpi(int, UINT);
BOOL WINAPI AdjustWindowRectExForDpi(LPRECT, DWORD, BOOL, DWORD, UINT);
} // extern "C"

namespace QWK {

    // DWM attribute identifiers use DWORD independently of the SDK version.
    inline constexpr DWORD kDwmDarkModeBefore20H1 = 19;
    inline constexpr DWORD kDwmDarkMode = 20;
    inline constexpr DWORD kDwmCornerPreference = 33;
    inline constexpr DWORD kDwmBorderColor = 34;
    inline constexpr DWORD kDwmVisibleFrameBorderThickness = 37;
    inline constexpr DWORD kDwmSystemBackdropType = 38;

    // Windows 11 21H2 uses a private Mica attribute. Build 22621 added the backdrop type.
    inline constexpr DWORD kDwmMicaEffect = 1029;

    // Values of DWM_SYSTEMBACKDROP_TYPE.
    inline constexpr int kBackdropAuto = 0;
    inline constexpr int kBackdropMainWindow = 2;
    inline constexpr int kBackdropTransientWindow = 3;
    inline constexpr int kBackdropTabbedWindow = 4;

    enum class WindowCompositionAttribute : int { AccentPolicy = 19 };

    // State and flag values of ACCENT_POLICY.
    inline constexpr DWORD kAccentDisabled = 0;
    inline constexpr DWORD kAccentBlurBehind = 3;
    inline constexpr DWORD kAccentAcrylicBlurBehind = 4;
    inline constexpr DWORD kAccentNone = 0;
    inline constexpr DWORD kAccentAcrylicWithLuminosity = 482;

    struct ACCENT_POLICY {
        DWORD dwAccentState;
        DWORD dwAccentFlags;
        DWORD dwGradientColor; // #AABBGGRR
        DWORD dwAnimationId;
    };

    struct WINDOWCOMPOSITIONATTRIBDATA {
        WindowCompositionAttribute Attrib;
        PVOID pvData;
        SIZE_T cbData;
    };
    using PWINDOWCOMPOSITIONATTRIBDATA = WINDOWCOMPOSITIONATTRIBDATA *;

    enum class PreferredAppMode : int {
        // Behavior before Windows 10 1809. The application does not support the dark mode.
        Default = 0,
        // Windows 10 1903 and later. The dark mode is used regardless of the system theme.
        Dark = 2,
        // Windows 10 1903 and later. The light mode is used regardless of the system theme.
        Light = 3,
    };

    using SetWindowCompositionAttributePtr = BOOL(WINAPI *)(HWND, PWINDOWCOMPOSITIONATTRIBDATA);

    // Win10 1809 (10.0.17763)
    using AllowDarkModeForAppPtr = BOOL(WINAPI *)(BOOL); // Ordinal 135
    using FlushMenuThemesPtr = VOID(WINAPI *)(VOID);     // Ordinal 136
    // Win10 1903 (10.0.18362)
    using SetPreferredAppModePtr = PreferredAppMode(WINAPI *)(PreferredAppMode); // Ordinal 135

    /** @brief Windows entry points resolved once in Core for all modules. */
    struct DynamicApis final {
        [[nodiscard]] static QWK_CORE_EXPORT const DynamicApis &instance();

#define DYNAMIC_API_DECLARE(NAME) decltype(&::NAME) p##NAME = nullptr

        DYNAMIC_API_DECLARE(DwmFlush);
        DYNAMIC_API_DECLARE(DwmGetWindowAttribute);
        DYNAMIC_API_DECLARE(DwmSetWindowAttribute);
        DYNAMIC_API_DECLARE(DwmExtendFrameIntoClientArea);
        DYNAMIC_API_DECLARE(GetDpiForWindow);
        DYNAMIC_API_DECLARE(IsWindowArranged);
        DYNAMIC_API_DECLARE(GetDpiForSystem);
        DYNAMIC_API_DECLARE(GetSystemMetricsForDpi);
        DYNAMIC_API_DECLARE(AdjustWindowRectExForDpi);
        DYNAMIC_API_DECLARE(GetDpiForMonitor);

#undef DYNAMIC_API_DECLARE

        SetWindowCompositionAttributePtr pSetWindowCompositionAttribute = nullptr;
        AllowDarkModeForAppPtr pAllowDarkModeForApp = nullptr;
        FlushMenuThemesPtr pFlushMenuThemes = nullptr;
        SetPreferredAppModePtr pSetPreferredAppMode = nullptr;

    private:
        DynamicApis();
        Q_DISABLE_COPY_MOVE(DynamicApis)
    };

}
