// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
// SPDX-License-Identifier: Apache-2.0

#include "qwindowkit_windows.h"

#include <cstring>

using QWK_NTSTATUS = long;

namespace QWK {

    static QWK_OSVERSIONINFOW GetRealOSVersionImpl() {
        HMODULE hMod = ::GetModuleHandleW(L"ntdll.dll");
        Q_ASSERT(hMod);
        using RtlGetVersionPtr = QWK_NTSTATUS(WINAPI *)(QWK_OSVERSIONINFOW*);
        auto pRtlGetVersion =
            reinterpret_cast<RtlGetVersionPtr>(::GetProcAddress(hMod, "RtlGetVersion"));
        Q_ASSERT(pRtlGetVersion);
        QWK_OSVERSIONINFOW rovi{};
        rovi.dwOSVersionInfoSize = sizeof(rovi);
        pRtlGetVersion(&rovi);
        return rovi;
    }

    namespace Private {

        std::optional<DWORD> readRegistryDword(HKEY parent, const wchar_t *subKey,
                                               const wchar_t *valueName) {
            HKEY key = nullptr;
            if (::RegOpenKeyExW(parent, subKey, 0, KEY_READ, &key) != ERROR_SUCCESS)
                return std::nullopt;

            // The buffer holds the largest accepted type. A larger value fails with
            // ERROR_MORE_DATA. Type and data are read together because a value may change
            // between separate queries.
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

        QWK_OSVERSIONINFOW GetRealOSVersion() {
            static const auto result = GetRealOSVersionImpl();
            return result;
        }

    }
}
