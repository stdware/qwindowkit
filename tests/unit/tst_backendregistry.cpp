/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>
#include <QtTest/QTest>

#include <QWKCore/windowchrome.h>
#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/qwkconfig.h>

#include "../shared/fakebackend.h"
#include "../shared/offscreenwarnings.h"
#include "../shared/offscreenmain.h"

using namespace Qt::StringLiterals;

using QWK::BackendRegistry;
using QWK::WindowChrome;

/*
 * Tests of the selection of the backend by the name of the platform plugin. The native backends
 * serve only their own plugins, and the Qt backend serves the offscreen plugin of the test.
 */
class BackendRegistryTest final : public QObject {
    Q_OBJECT
public:
    BackendRegistryTest() = default;
    ~BackendRegistryTest() override;

private Q_SLOTS:
    void initTestCase() {
        QwkTest::dropOffscreenPlatformWarnings();
    }

    void offscreenSelectsTheQtBackend() {
        QCOMPARE(QGuiApplication::platformName(), u"offscreen"_s);
        QCOMPARE(BackendRegistry::select().displayName(), u"qt"_s);
        QCOMPARE(&BackendRegistry::select(), &QWK::qtBackendDescriptor);

        QWindow window;
        WindowChrome::of(&window);
        QVERIFY(window.flags() & Qt::FramelessWindowHint);
    }

    void overrideTakesPrecedence() {
        {
            QwkTest::FakeBackendGuard guard;
            QCOMPARE(&BackendRegistry::select(), &QwkTest::fakeBackendDescriptor);
        }
        QCOMPARE(&BackendRegistry::select(), &QWK::qtBackendDescriptor);
    }

    void qtBackendDrawsTheBorderOnly() {
        const auto &qt = QWK::qtBackendDescriptor;
        for (int effect = WindowChrome::Blur; effect <= WindowChrome::LiquidGlassClear; ++effect)
            QVERIFY(!qt.isEffectSupported(WindowChrome::Effect(effect)));
        // The window of the Qt backend is frameless, and the modules draw its border.
        for (int feature = WindowChrome::SystemMenu;
             feature <= WindowChrome::WindowCornerPreference; ++feature) {
            QCOMPARE(qt.isFeatureSupported(WindowChrome::Feature(feature)),
                     feature == WindowChrome::BorderColor);
        }
    }

    void nativeBackendServesOnlyItsPlugin() {
        const QStringList others = {u"offscreen"_s, u"minimal"_s, u"vnc"_s};
#if defined(Q_OS_MACOS)
        const auto &native = QWK::cocoaBackendDescriptor;
        QVERIFY(native.matches(u"cocoa"_s));
#elif defined(Q_OS_WINDOWS)
        const auto &native = QWK::win32BackendDescriptor;
        QVERIFY(native.matches(u"windows"_s));
        QVERIFY(native.matches(u"direct2d"_s));
#else
        const auto &native = QWK::x11BackendDescriptor;
        QVERIFY(!QWK::waylandBackendDescriptor.matches(u"offscreen"_s));
#endif
        for (const auto &name : others)
            QVERIFY2(!native.matches(name), qUtf8Printable(name));
    }

private:
    Q_DISABLE_COPY_MOVE(BackendRegistryTest)
};

BackendRegistryTest::~BackendRegistryTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QGuiApplication, BackendRegistryTest>(argc, argv);
}

#include "tst_backendregistry.moc"
