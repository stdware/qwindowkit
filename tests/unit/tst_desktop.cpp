/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>
#include <QtTest/QTest>

#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/platformbackend_p.h>
#include <QWKCore/private/windowchrome_p.h>
#include <QWKCore/windowchrome.h>

#include "../shared/windowexposure.h"

using QWK::WindowChrome;
using namespace Qt::StringLiterals;

/** @brief Exercises a native platform selection without a descriptor override. */
class DesktopTest final : public QObject {
    Q_OBJECT
public:
    DesktopTest() = default;
    ~DesktopTest() override;

private Q_SLOTS:
    void independentWindowLifetimes() {
        QWindow first, second;
        const auto original = first.flags();
        const auto chrome = WindowChrome::of(&first);
        const auto other = WindowChrome::of(&second);
        QVERIFY(chrome && other);
        first.create();
        second.create();
        const auto host = QWK::WindowChromePrivate::get(chrome);
        const auto peer = QWK::WindowChromePrivate::get(other);
        QVERIFY(host->backend() && peer->backend());
        const auto current = peer->backend()->attachmentGuard();
        QVERIFY(current());
        chrome->setSystemMenuEnabled(false);
        for (int cycle = 0; cycle < 2; ++cycle) {
            QVERIFY(host->backend());
            const auto attached = host->backend()->attachmentGuard();
            QVERIFY(attached());
            chrome->setEnabled(false);
            QVERIFY(!attached());
            QCOMPARE(first.flags(), original);
            QVERIFY(current() && other->isSystemMenuEnabled());
            chrome->resetEnabled();
            QVERIFY(!attached());
            QVERIFY(host->backend() && host->backend()->windowId());
            QVERIFY(!chrome->isSystemMenuEnabled());
            QVERIFY(first.flags().testFlag(Qt::FramelessWindowHint));
        }
        first.destroy();
        QVERIFY(current());
        second.destroy();
        QVERIFY(!current());
    }

    void platformLifecycle() {
        const auto platform = QGuiApplication::platformName();
        const auto expected = QString::fromUtf8(qgetenv("QWK_EXPECT_BACKEND"));
        QCOMPARE(QWK::BackendRegistry::select().displayName(), expected);
        QCOMPARE(platform, expected == u"x11"  ? u"xcb"_s
                           : expected == u"qt" ? u"offscreen"_s
                                               : u"wayland"_s);
        QWindow window;
        window.resize(400, 240);
        const auto originalFlags = window.flags();
        const auto chrome = WindowChrome::of(&window);
        QVERIFY(chrome);
        chrome->setHitTestFunction([](QPoint pos) {
            return pos.y() < 32 ? WindowChrome::Caption : WindowChrome::Interactive;
        });
        QCOMPARE(WindowChrome::isFeatureSupported(WindowChrome::SystemMenu), expected != u"qt");
        for (int cycle = 0; cycle < 2; ++cycle) {
            QVERIFY(QwkTest::showAndWait(&window));
            QVERIFY(window.flags().testFlag(Qt::FramelessWindowHint));
            QCOMPARE(chrome->roleAt({40, 20}), WindowChrome::Caption);
            QCOMPARE(chrome->roleAt({40, 60}), WindowChrome::Interactive);
            const auto cursor = window.cursor();
            const auto move = [&window](QPoint pos) {
                QMouseEvent event(QEvent::MouseMove, pos, pos, window.mapToGlobal(pos),
                                  Qt::NoButton, Qt::NoButton, {});
                QCoreApplication::sendEvent(&window, &event);
            };
            move({1, 60});
            QCOMPARE(window.cursor().shape(), Qt::SizeHorCursor);
            move({30, 60});
            QCOMPARE(window.cursor().shape(), cursor.shape());
            if (expected != u"qt")
                chrome->showSystemMenu(window.mapToGlobal(QPoint(40, 20)));
            window.hide();
            window.destroy();
        }
        chrome->setEnabled(false);
        QCOMPARE(window.flags(), originalFlags);
    }

private:
    Q_DISABLE_COPY_MOVE(DesktopTest)
};

DesktopTest::~DesktopTest() = default;

QTEST_MAIN(DesktopTest)

#include "tst_desktop.moc"
