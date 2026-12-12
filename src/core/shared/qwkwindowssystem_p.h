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

// Settings and metrics of the system, which apply to every window.

#include <QtGui/QColor>
#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>

#include "qwkwindowsapi_p.h"

// The header must not be included in headers other than the Windows helpers of shared/.

namespace QWK {

    [[nodiscard]] inline bool isWindowFrameBorderColorized() {
        return Private::readRegistryDword(HKEY_CURRENT_USER, LR"(Software\Microsoft\Windows\DWM)",
                                          L"ColorPrevalence")
                   .value_or(0) != 0;
    }

    [[nodiscard]] inline bool isDarkThemeActive() {
        return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    }

    [[nodiscard]] inline QColor accentColor() {
        const auto value = Private::readRegistryDword(
            HKEY_CURRENT_USER, LR"(Software\Microsoft\Windows\DWM)", L"AccentColor");
        if (!value) {
            return {};
        }
        // The registry stores #AABBGGRR, and Qt expects #AARRGGBB.
        QColor color = QColor::fromRgba(*value);
        return QColor::fromRgb(color.blue(), color.green(), color.red(), color.alpha());
    }

    [[nodiscard]] inline quint32 systemDpi() {
        const DynamicApis &apis = DynamicApis::instance();
        if (apis.pGetDpiForSystem)
            return apis.pGetDpiForSystem();

        HDC hdc = ::GetDC(nullptr);
        if (!hdc)
            return USER_DEFAULT_SCREEN_DPI;
        const int dpiX = ::GetDeviceCaps(hdc, LOGPIXELSX);
        ::ReleaseDC(nullptr, hdc);
        return dpiX > 0 ? quint32(dpiX) : quint32(USER_DEFAULT_SCREEN_DPI);
    }

    [[nodiscard]] inline int systemMetricsForDpi(int index, quint32 dpi) {
        Q_ASSERT(dpi);
        if (!dpi)
            return 0;

        const DynamicApis &apis = DynamicApis::instance();
        if (apis.pGetSystemMetricsForDpi) {
            return apis.pGetSystemMetricsForDpi(index, dpi);
        }
        /*
         * GetSystemMetrics() returns values for the system DPI. The value is scaled to the
         * requested DPI with the same integer rounding function as Windows.
         */
        return ::MulDiv(::GetSystemMetrics(index), int(dpi), int(systemDpi()));
    }

}
