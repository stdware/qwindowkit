/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QCoreApplication>
#include <QtCore/QList>

#include <QWKCore/windowchrome.h>

/** @brief Translated menu entry shared by the Widgets and Quick examples. */
template <class Value>
struct WindowOption final {
    Value value;
    QString label;
};

[[nodiscard]] inline QList<WindowOption<QWK::WindowChrome::CornerPreference>> cornerOptions() {
    using enum QWK::WindowChrome::CornerPreference;
    return {
        {DefaultCorners,      QCoreApplication::translate("WindowOptions", "System default")},
        {SquareCorners,       QCoreApplication::translate("WindowOptions", "Square")        },
        {RoundedCorners,      QCoreApplication::translate("WindowOptions", "Rounded")       },
        {SmallRoundedCorners, QCoreApplication::translate("WindowOptions", "Small rounded") },
    };
}

[[nodiscard]] inline QList<WindowOption<QWK::WindowChrome::Effect>> effectOptions() {
    using enum QWK::WindowChrome::Effect;
    QList<WindowOption<QWK::WindowChrome::Effect>> options = {
        {NoEffect,         QCoreApplication::translate("WindowOptions", "None")              },
        {Blur,             QCoreApplication::translate("WindowOptions", "Blur")              },
        {Acrylic,          QCoreApplication::translate("WindowOptions", "Acrylic")           },
        {Mica,             QCoreApplication::translate("WindowOptions", "Mica")              },
        {MicaAlt,          QCoreApplication::translate("WindowOptions", "Mica Alt")          },
        {LiquidGlass,      QCoreApplication::translate("WindowOptions", "Liquid Glass")      },
        {LiquidGlassClear, QCoreApplication::translate("WindowOptions", "Clear Liquid Glass")},
    };
    options.removeIf(
        [](const auto &option) { return !QWK::WindowChrome::isEffectSupported(option.value); });
    return options;
}
