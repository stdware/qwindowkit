/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QHash>
#include <QtCore/QVariant>

#include <QWKCore/windowchrome.h>

namespace QwkTest {
    struct PropertyValues final {
        QVariant initial;
        QVariant changed;
    };

    [[nodiscard]] inline QHash<QByteArray, PropertyValues> chromeProperties() {
        using namespace Qt::StringLiterals;
        using QWK::WindowChrome;
        // Public defaults and representative writes are independent of the settings implementation.
        return {
            {"enabled"_ba,                {true, false}                 },
            {"effect"_ba,
             {QVariant::fromValue(WindowChrome::NoEffect),
              QVariant::fromValue(WindowChrome::Mica)}                  },
            {"effectTint"_ba,             {QColor(), QColor(Qt::green)} },
            {"effectCornerRadius"_ba,     {qreal(0), qreal(9)}          },
            {"windowCornerPreference"_ba,
             {QVariant::fromValue(WindowChrome::DefaultCorners),
              QVariant::fromValue(WindowChrome::RoundedCorners)}        },
            {"borderColor"_ba,            {QColor(), QColor(Qt::blue)}  },
            {"inactiveBorderColor"_ba,    {QColor(), QColor(Qt::yellow)}},
            {"borderWidth"_ba,            {qreal(1), qreal(3)}          },
            {"systemMenuEnabled"_ba,      {true, false}                 },
            {"nativeButtonsVisible"_ba,   {true, false}                 },
        };
    }
}
