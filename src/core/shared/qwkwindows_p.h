/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 *
 * The header provides the Windows version queries, the registry access and the message
 * definitions. It includes <QtCore/qt_windows.h> after defining _USER32_ and _DWMAPI_, which
 * declares the functions of user32 and dwmapi without __declspec(dllimport). Qt 6.9 requires
 * Windows 10 1809, therefore no query for an earlier version exists.
 */

#ifndef _USER32_
#  define _USER32_
#endif

#ifndef _DWMAPI_
#  define _DWMAPI_
#endif

#include <QtCore/qt_windows.h>

#include <QWKCore/qwkglobal.h>

#include <cwchar>
#include <optional>

/**
 * @def GET_X_LPARAM(lp)
 * @brief Extracts the signed x-coordinate from the @c LPARAM of a mouse message, as
 *        @c <windowsx.h> does.
 */
#ifndef GET_X_LPARAM
#  define GET_X_LPARAM(lp) (static_cast<int>(static_cast<short>(LOWORD(lp))))
#endif

/**
 * @def GET_Y_LPARAM(lp)
 * @brief Extracts the signed y-coordinate from the @c LPARAM of a mouse message, as
 *        @c <windowsx.h> does.
 */
#ifndef GET_Y_LPARAM
#  define GET_Y_LPARAM(lp) (static_cast<int>(static_cast<short>(HIWORD(lp))))
#endif

/**
 * @def RECT_WIDTH(rect)
 * @brief Evaluates to the width of a @c RECT.
 */
#ifndef RECT_WIDTH
#  define RECT_WIDTH(rect) ((rect).right - (rect).left)
#endif

/**
 * @def RECT_HEIGHT(rect)
 * @brief Evaluates to the height of a @c RECT.
 */
#ifndef RECT_HEIGHT
#  define RECT_HEIGHT(rect) ((rect).bottom - (rect).top)
#endif

/**
 * @def USER_DEFAULT_SCREEN_DPI
 * @brief Resolution of a display at 100 percent scaling, 96 dots per inch.
 */
#ifndef USER_DEFAULT_SCREEN_DPI
#  define USER_DEFAULT_SCREEN_DPI (96)
#endif

/*
 * The following messages are undocumented, and the Windows SDK does not define them. The names
 * and values are taken from the following sources:
 * https://github.com/tinysec/public/blob/master/win32k/MessageTable.md
 * https://ulib.sourceforge.io/doxy/a00239.html
 */

/**
 * @def WM_UAHDESTROYWINDOW
 * @brief Undocumented message with the value 0x0090.
 */
#ifndef WM_UAHDESTROYWINDOW
#  define WM_UAHDESTROYWINDOW (0x0090)
#endif

/**
 * @def WM_UNREGISTER_WINDOW_SERVICES
 * @brief Undocumented message with the value 0x0272.
 */
#ifndef WM_UNREGISTER_WINDOW_SERVICES
#  define WM_UNREGISTER_WINDOW_SERVICES (0x0272)
#endif

/**
 * @def WM_NCUAHDRAWCAPTION
 * @brief Undocumented message with the value 0x00AE.
 */
#ifndef WM_NCUAHDRAWCAPTION
#  define WM_NCUAHDRAWCAPTION (0x00AE)
#endif

/**
 * @def WM_NCUAHDRAWFRAME
 * @brief Undocumented message with the value 0x00AF.
 */
#ifndef WM_NCUAHDRAWFRAME
#  define WM_NCUAHDRAWFRAME (0x00AF)
#endif

/**
 * @def WM_NCPOINTERUPDATE
 * @brief Pointer message 0x0241 of Windows 8, which the Windows 7 SDK does not define.
 */
#ifndef WM_NCPOINTERUPDATE
#  define WM_NCPOINTERUPDATE (0x0241)
#endif

/**
 * @def WM_NCPOINTERDOWN
 * @brief Pointer message 0x0242 of Windows 8, which the Windows 7 SDK does not define.
 */
#ifndef WM_NCPOINTERDOWN
#  define WM_NCPOINTERDOWN (0x0242)
#endif

/**
 * @def WM_NCPOINTERUP
 * @brief Pointer message 0x0243 of Windows 8, which the Windows 7 SDK does not define.
 */
#ifndef WM_NCPOINTERUP
#  define WM_NCPOINTERUP (0x0243)
#endif

namespace QWK {

    /** @brief Windows releases with distinct native capabilities. */
    enum class WindowsBuild : DWORD {
        Win10_1903 = 18362,
        Win10_20H1 = 19041,
        Win11 = 22000,
        Win11_22H2 = 22621
    };

    /** @brief Returns whether the running system is at least the specified Windows release. */
    [[nodiscard]] QWK_CORE_EXPORT bool isWindowsBuildOrGreater(WindowsBuild build);

    namespace Private {

        /**
         * @brief Reads a numeric registry value.
         *
         * @param parent An open key or a predefined key such as @c HKEY_CURRENT_USER.
         * @param subKey The path of the key below @a parent.
         * @param valueName The name of the value, or @c nullptr for the default value.
         * @return The value if it has the type @c REG_DWORD, or the type @c REG_QWORD and a value
         *         within the range of @c DWORD. @c std::nullopt if the key or the value is missing
         *         or unreadable, if the value has another type or size, and if a @c REG_QWORD value
         *         exceeds the range of @c DWORD. @c std::nullopt is distinct from a stored zero.
         */
        [[nodiscard]] QWK_CORE_EXPORT std::optional<DWORD>
            readRegistryDword(HKEY parent, const wchar_t *subKey, const wchar_t *valueName);

    }

    /** @brief Returns whether the native frame colors need to be refreshed. */
    [[nodiscard]] inline bool isFrameColorChange(UINT message) {
        return message == WM_THEMECHANGED || message == WM_SYSCOLORCHANGE ||
               message == WM_DWMCOLORIZATIONCOLORCHANGED;
    }

    /**
     * @brief Returns whether a @c WM_SETTINGCHANGE message reports a change of the system color
     *        settings.
     *
     * @param wParam The @c WPARAM of the message.
     * @param lParam The @c LPARAM of the message.
     * @return @c true if @a wParam is zero and @a lParam names the section
     *         @c ImmersiveColorSet, which Windows sends after the light or dark mode or the accent
     *         color has changed. @c false otherwise.
     */
    [[nodiscard]] inline bool isImmersiveColorSetChange(WPARAM wParam, LPARAM lParam) {
        return !wParam && lParam &&
               std::wcscmp(reinterpret_cast<LPCWSTR>(lParam), L"ImmersiveColorSet") == 0;
    }

}
