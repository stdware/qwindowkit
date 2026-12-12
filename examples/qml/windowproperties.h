/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QVariant>
#include "../shared/windowoptions.h"

/** @brief Returns the required initial properties of AppWindow. */
[[nodiscard]] inline QVariantMap windowProperties() {
    using namespace Qt::StringLiterals;
    const auto menuModel = [](const auto &options) {
        QVariantList model;
        for (const auto &option : options)
            model.append(QVariantMap{
                {u"label"_s, option.label     },
                {u"value"_s, int(option.value)}
            });
        return model;
    };
    return {
        {u"cornerOptions"_s, menuModel(cornerOptions())},
        {u"effectOptions"_s, menuModel(effectOptions())}
    };
}
