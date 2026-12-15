/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtTest/QTest>

#include <initializer_list>

namespace QwkTest {

    /** @brief Uses each UTF-8 scenario name as both the row tag and the test input. */
    inline void addScenarios(std::initializer_list<const char *> names) {
        QTest::addColumn<QString>("scenario");
        for (const auto name : names)
            QTest::newRow(name) << QString::fromUtf8(name);
    }

}
