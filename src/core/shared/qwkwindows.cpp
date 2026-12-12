/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "qwkwindows_p.h"

#include <QtCore/private/qsystemlibrary_p.h>

#include <cstring>

#include "qwkwindowsapi_p.h"

/** @brief Return type of the native API functions, which the SDK declares in a kernel header. */
using QWK_NTSTATUS = long;

namespace QWK {

    /**
     * @brief Returns the version of the running system from @c RtlGetVersion().
     *
     * @c GetVersionEx() reports the version from the manifest of the application instead of the
     * running version, therefore the function calls the native API.
     */
    [[nodiscard]] static OSVERSIONINFOW readWindowsVersion() {
        HMODULE hMod = ::GetModuleHandleW(L"ntdll.dll");
        if (!hMod) [[unlikely]]
            return {};
        using RtlGetVersionPtr = QWK_NTSTATUS(WINAPI *)(OSVERSIONINFOW *);
        /*
         * The conversion passes through void (*)(), which -Wcast-function-type of GCC accepts for
         * every function type, unlike FARPROC.
         */
        auto pRtlGetVersion = reinterpret_cast<RtlGetVersionPtr>(
            reinterpret_cast<void (*)()>(::GetProcAddress(hMod, "RtlGetVersion")));
        OSVERSIONINFOW rovi = {};
        rovi.dwOSVersionInfoSize = sizeof(rovi);
        if (!pRtlGetVersion || pRtlGetVersion(&rovi) < 0) [[unlikely]]
            return {};
        return rovi;
    }

    namespace Private {

        std::optional<DWORD> readRegistryDword(HKEY parent, const wchar_t *subKey,
                                               const wchar_t *valueName) {
            HKEY key = nullptr;
            if (::RegOpenKeyExW(parent, subKey, 0, KEY_READ, &key) != ERROR_SUCCESS)
                return std::nullopt;

            /*
             * The buffer holds the largest accepted type. A larger value fails with
             * ERROR_MORE_DATA. Type and data are read together because a value may change
             * between separate queries.
             */
            BYTE buffer[sizeof(ULONGLONG)] = {};
            DWORD type = REG_NONE;
            DWORD size = sizeof(buffer);
            const auto status = ::RegQueryValueExW(key, valueName, nullptr, &type, buffer, &size);
            ::RegCloseKey(key);
            if (status != ERROR_SUCCESS)
                return std::nullopt;

            if (type == REG_DWORD && size == sizeof(DWORD)) {
                DWORD value;
                std::memcpy(&value, buffer, sizeof(value));
                return value;
            }
            if (type == REG_QWORD && size == sizeof(ULONGLONG)) {
                ULONGLONG value;
                std::memcpy(&value, buffer, sizeof(value));
                if (value > MAXDWORD)
                    return std::nullopt;
                return static_cast<DWORD>(value);
            }
            return std::nullopt;
        }

    }

    bool isWindowsBuildOrGreater(WindowsBuild build) {
        static const auto version = readWindowsVersion();
        return version.dwMajorVersion > 10 ||
               (version.dwMajorVersion == 10 &&
                (version.dwMinorVersion > 0 || version.dwBuildNumber >= static_cast<DWORD>(build)));
    }

    const DynamicApis &DynamicApis::instance() {
        static const DynamicApis apis;
        return apis;
    }

    DynamicApis::DynamicApis() {
#define DYNAMIC_API_RESOLVE(DLL, NAME)                                                             \
    p##NAME = reinterpret_cast<decltype(p##NAME)>(DLL.resolve(#NAME))

        using namespace Qt::StringLiterals;

        QSystemLibrary user32(u"user32"_s);
        DYNAMIC_API_RESOLVE(user32, GetDpiForWindow);
        DYNAMIC_API_RESOLVE(user32, IsWindowArranged);
        DYNAMIC_API_RESOLVE(user32, GetDpiForSystem);
        DYNAMIC_API_RESOLVE(user32, GetSystemMetricsForDpi);
        DYNAMIC_API_RESOLVE(user32, SetWindowCompositionAttribute);
        DYNAMIC_API_RESOLVE(user32, AdjustWindowRectExForDpi);

        QSystemLibrary shcore(u"shcore"_s);
        DYNAMIC_API_RESOLVE(shcore, GetDpiForMonitor);

        QSystemLibrary dwmapi(u"dwmapi"_s);
        DYNAMIC_API_RESOLVE(dwmapi, DwmFlush);
        DYNAMIC_API_RESOLVE(dwmapi, DwmGetWindowAttribute);
        DYNAMIC_API_RESOLVE(dwmapi, DwmSetWindowAttribute);
        DYNAMIC_API_RESOLVE(dwmapi, DwmExtendFrameIntoClientArea);

#undef DYNAMIC_API_RESOLVE

#define UNDOC_API_RESOLVE(DLL, NAME, ORDINAL)                                                      \
    p##NAME = reinterpret_cast<decltype(p##NAME)>(DLL.resolve(MAKEINTRESOURCEA(ORDINAL)))

        QSystemLibrary uxtheme(u"uxtheme"_s);
        UNDOC_API_RESOLVE(uxtheme, FlushMenuThemes, 136);
        /*
         * Ordinal 135 is AllowDarkModeForApp() on Windows 10 1809 and SetPreferredAppMode()
         * since Windows 10 1903, therefore only the function of the running build is
         * resolved. An earlier implementation resolved both, and the light color scheme
         * passed PAM_LIGHT as TRUE to AllowDarkModeForApp() on Windows 10 1809.
         */
        if (isWindowsBuildOrGreater(WindowsBuild::Win10_1903)) {
            UNDOC_API_RESOLVE(uxtheme, SetPreferredAppMode, 135);
        } else {
            UNDOC_API_RESOLVE(uxtheme, AllowDarkModeForApp, 135);
        }

#undef UNDOC_API_RESOLVE
    }

}
