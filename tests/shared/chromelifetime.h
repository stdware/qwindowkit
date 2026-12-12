/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtTest/QTest>

#include "fakebackend.h"

namespace QwkTest {

    /** @brief Checks destruction inside the attachment callback of a newly resolved host. */
    template <class Chrome, class Window>
    void checkDestructionDuringCreation() {
        FakeBackendGuard guard;
        Window window;
        window.create();
        guard.callbacks.onAttached = [&window](auto *) { delete Chrome::find(&window); };
        QVERIFY(!QWK::WindowChrome::of(&window));
        QVERIFY(!QWK::WindowChrome::find(&window));
        QCOMPARE(guard.log.created, 1);
        QCOMPARE(guard.log.destroyed, 1);
    }

    /** @brief Checks that host destruction detaches once without restoring the native frame. */
    inline void checkHostDestruction(const QWK::WindowChrome *chrome, const FakeBackendLog &log) {
        QVERIFY(!chrome);
        QCOMPARE(log.destroyed, 1);
        QCOMPARE(log.detached, 1);
        QCOMPARE(log.restoreStates, QList<bool>{false});
    }

}
