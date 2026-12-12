/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtTest/QTest>

namespace QwkTest {

    /** @brief Runs a GUI suite with the same platform and renderer as the CTest fixture. */
    template <class Application, class Test>
    int runOffscreen(int argc, char **argv) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
#ifdef QT_QUICK_LIB
        qputenv("QT_QUICK_BACKEND", "software");
#endif
        Application app(argc, argv);
        Test test;
        return QTest::qExec(&test, argc, argv);
    }

}
