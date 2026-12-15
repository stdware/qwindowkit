/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QOperatingSystemVersion>
#include <QtCore/QRegularExpression>
#include <QtCore/qt_windows.h>
#include <QtGui/QWindow>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>

#include <QWKWidgets/widgetchrome.h>
#ifdef TEST_QUICK
#  include <QWKQuick/quickchrome.h>
#endif
#ifdef QWK_TEST_APP_WINDOW
#  include <QtQml/QQmlComponent>
#  include <QtQml/QQmlEngine>
#  include <QWKQuick/qwkquickglobal.h>
#  include <memory>
#  include "../../examples/qml/windowproperties.h"
#endif

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using QWK::WindowChrome;

namespace {
    /** @brief Returns the native client size, or an invalid size on failure. */
    QSize clientSize(HWND hwnd) {
        RECT rect = {};
        if (!::GetClientRect(hwnd, &rect))
            return {};
        return {int(rect.right), int(rect.bottom)};
    }

    void checkStayOnTop(QWindow *window, WindowChrome *chrome) {
        const auto hwnd = reinterpret_cast<HWND>(window->winId());
        QVERIFY(QwkTest::waitForExposure(window));
        const auto size = clientSize(hwnd);
        QVERIFY(size.isValid());
        constexpr LONG_PTR mask =
            WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
        const auto frameStyle = [hwnd] { return ::GetWindowLongPtrW(hwnd, GWL_STYLE) & mask; };
        const auto style = frameStyle();
        QVERIFY(!(style & WS_SYSMENU));
        for (bool pinned : {true, false}) {
            chrome->activateButton(WindowChrome::StayOnTop);
            QCOMPARE(window->winId(), reinterpret_cast<WId>(hwnd));
            QVERIFY(::IsWindowVisible(hwnd));
            QCOMPARE(window->flags().testFlag(Qt::WindowStaysOnTopHint), pinned);
            QCOMPARE(bool(::GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST), pinned);
            QCOMPARE(frameStyle(), style);
            QCOMPARE(clientSize(hwnd), size);
        }
        chrome->setEnabled(false);
        QVERIFY(frameStyle() & WS_SYSMENU);
    }
}

class Win32FrameTest final : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void clientGeometry_data() {
        QTest::addColumn<bool>("early");
        QTest::addColumn<bool>("fixed");
        QTest::newRow("fixed-before-show") << true << true;
        QTest::newRow("fixed-after-show") << false << true;
        QTest::newRow("resizable-before-show") << true << false;
        QTest::newRow("resizable-after-show") << false << false;
    }

    void clientGeometry() {
        QFETCH(bool, early);
        QFETCH(bool, fixed);
        QWidget widget;
        const QSize size(400, 260);
        if (fixed)
            widget.setFixedSize(size);
        else
            widget.resize(size);
        auto chrome = early ? QWK::WidgetChrome::of(&widget) : nullptr;
        widget.show();
        const auto hwnd = reinterpret_cast<HWND>(widget.winId());
        QVERIFY(QwkTest::waitForExposure(widget.windowHandle()));
        const QSize nativeSize = size * widget.devicePixelRatioF();
        QCOMPARE(clientSize(hwnd), nativeSize);
        if (!early)
            chrome = QWK::WidgetChrome::of(&widget);
        for (bool enabled : {true, false, true, false}) {
            chrome->setEnabled(enabled);
            QCOMPARE(clientSize(hwnd), nativeSize);
            QCOMPARE(widget.size(), size);
            if (fixed) {
                QCOMPARE(widget.minimumSize(), size);
                QCOMPARE(widget.maximumSize(), size);
            }
        }
    }

    void nativeWindowCorners() {
        QCOMPARE(WindowChrome::isFeatureSupported(WindowChrome::WindowCornerPreference),
                 QOperatingSystemVersion::current() >= QOperatingSystemVersion::Windows11);
        QTest::failOnWarning(QRegularExpression(u"window corner preference"_s));
        QWidget widget;
        widget.resize(400, 260);
        auto chrome = QWK::WidgetChrome::of(&widget);
        chrome->setWindowCornerPreference(WindowChrome::SquareCorners);
        widget.show();
        const auto hwnd = reinterpret_cast<HWND>(widget.winId());
        QVERIFY(QwkTest::waitForExposure(widget.windowHandle()));
        const auto size = clientSize(hwnd);
        for (auto preference : {WindowChrome::RoundedCorners, WindowChrome::SmallRoundedCorners,
                                WindowChrome::DefaultCorners, WindowChrome::SquareCorners}) {
            chrome->setWindowCornerPreference(preference);
            QCOMPARE(chrome->windowCornerPreference(), preference);
            QCOMPARE(widget.winId(), reinterpret_cast<WId>(hwnd));
            QCOMPARE(clientSize(hwnd), size);
        }
        chrome->setEnabled(false);
        chrome->resetEnabled();
        QCOMPARE(chrome->windowCornerPreference(), WindowChrome::SquareCorners);
        QCOMPARE(clientSize(hwnd), size);
    }

    void widgetsStayOnTop() {
        QWidget widget;
        auto chrome = QWK::WidgetChrome::of(&widget);
        widget.show();
        checkStayOnTop(widget.windowHandle(), chrome);
    }

#ifdef TEST_QUICK
    void quickStayOnTop() {
        QQuickWindow window;
        window.resize(400, 260);
        auto chrome = QWK::QuickChrome::of(&window);
        window.show();
        checkStayOnTop(&window, chrome);
#  if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        // A handler of flagsChanged can request a different frame during the same action.
        connect(
            &window, &QWindow::flagsChanged, &window,
            [&window] {
                window.setFlags(Qt::Window | Qt::CustomizeWindowHint | Qt::WindowTitleHint |
                                Qt::WindowStaysOnTopHint);
            },
            Qt::SingleShotConnection);
        chrome->resetEnabled();
        chrome->activateButton(WindowChrome::StayOnTop);
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        QVERIFY(!(::GetWindowLongPtrW(hwnd, GWL_STYLE) & (WS_MINIMIZEBOX | WS_MAXIMIZEBOX)));
#  endif
    }
#endif

#ifdef QWK_TEST_APP_WINDOW
    void exampleAlphaBuffer() {
        QWK::registerQmlTypes();
        QQmlEngine engine;
        engine.addImportPath(QString::fromUtf8(QWK_TEST_QML_IMPORT_PATH));
        QQmlComponent component(&engine,
                                QUrl::fromLocalFile(QString::fromUtf8(QWK_TEST_APP_WINDOW)));
        QVERIFY2(component.isReady(), qUtf8Printable(component.errorString()));
        const std::unique_ptr<QObject> root(
            component.createWithInitialProperties(windowProperties()));
        const auto window = qobject_cast<QQuickWindow *>(root.get());
        QVERIFY2(window, qUtf8Printable(component.errorString()));
        const auto chrome = QWK::QuickChrome::find(window);
        QVERIFY(chrome);
        chrome->setEffect(WindowChrome::Blur);
        QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
        for (bool enabled : {true, false, true}) {
            chrome->setEnabled(enabled);
            QVERIFY(window->requestedFormat().alphaBufferSize() > 0);
            QCOMPARE(window->color().alpha(), 0);
        }
        chrome->resetEffect();
        QVERIFY(window->requestedFormat().alphaBufferSize() > 0);
    }
#endif
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
#ifdef TEST_QUICK
    QQuickWindow::setDefaultAlphaBuffer(true);
#endif
    Win32FrameTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_win32frame.moc"
