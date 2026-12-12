/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtGui/QKeyEvent>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <QWKCore/windowchrome.h>

namespace QwkTest {
    /** @brief Checks native button replacement through settings and backend recreation. */
    template <class Area, class Button>
    void checkNativeButtons(QWK::WindowChrome *chrome, Area *area, Button *close) {
        QVERIFY(chrome && area && close);
        QVERIFY(area->isVisible());
        QVERIFY(!close->isVisible());
        chrome->setNativeButtonsVisible(false);
        QVERIFY(!area->isVisible());
        QVERIFY(close->isVisible());
        chrome->resetNativeButtonsVisible();
        QVERIFY(area->isVisible());
        chrome->setEnabled(false);
        QVERIFY(!area->isVisible());
        QVERIFY(close->isVisible());
        chrome->resetEnabled();
        QVERIFY(area->isVisible());
        QVERIFY(!close->isVisible());
    }

    // The Widgets button receives key events directly. Quick dispatches them through the window.
    template <class Target>
    void checkButtonKeys(Target *target, QSignalSpy &actions) {
        using QWK::WindowChrome;
        for (const auto key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter}) {
            QKeyEvent repeat(QEvent::KeyPress, key, Qt::NoModifier, QString(), true);
            QCoreApplication::sendEvent(target, &repeat);
            QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
            QVERIFY(actions.isEmpty());
            QTest::keyClick(target, key);
            QTRY_COMPARE(actions.size(), 1);
            const auto args = actions.takeFirst();
            QCOMPARE(args.at(0).value<WindowChrome::Role>(), WindowChrome::Close);
            QCOMPARE(args.at(1).value<WindowChrome::ButtonActivation>(), WindowChrome::Click);
        }
    }
}
