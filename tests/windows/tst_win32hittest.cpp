/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QProcess>
#include <QtCore/QTimer>
#include <QtCore/qt_windows.h>
#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>
#include <QtTest/QTest>

#include <QWKCore/qwkconfig.h>
#include <QWKCore/private/win32hittest_p.h>
#include <QWKCore/private/backendregistry_p.h>
#ifdef TEST_WIDGETS
#  include <QtWidgets/QApplication>
#  include <QWKWidgets/widgetchrome.h>
#endif
#ifdef TEST_QUICK
#  include <QtQml/QQmlComponent>
#  include <QtQml/QQmlEngine>
#  include <QWKQuick/quickchrome.h>
#endif

#include <cstdio>
#include <memory>

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {
    using QWK::WindowChrome;

    constexpr bool kSystemBorders = QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS);

    void reportReady(QWindow *window, const QString &backend) {
        const QJsonObject info{
            {u"hwnd"_s,        QString::number(quintptr(window->winId()))        },
            {u"backend"_s,     backend                                           },
            {u"dpr"_s,         window->devicePixelRatio()                        },
            {u"fixedWidth"_s,  window->minimumWidth() == window->maximumWidth()  },
            {u"fixedHeight"_s, window->minimumHeight() == window->maximumHeight()}
        };
        const auto json = QJsonDocument(info).toJson(QJsonDocument::Compact);
        std::printf("%s\n", json.constData());
        std::fflush(stdout);
    }

    int serveFixture(QWindow *window) {
        if (!QwkTest::waitForExposure(window))
            return 2;
        reportReady(window, QWK::BackendRegistry::select().displayName());
        return QCoreApplication::exec();
    }

    int runFixture(const QString &kind, const QString &constraint) {
        const bool fixedWidth = constraint == u"width"_s || constraint == u"both"_s;
        const bool fixedHeight = constraint == u"height"_s || constraint == u"both"_s;
        // Cleans up also if the test driver is interrupted before its normal cleanup.
        QTimer::singleShot(20s, qApp, [] { QCoreApplication::exit(3); });
#ifdef TEST_WIDGETS
        if (kind == u"widgets"_s) {
            QWidget window;
            window.setGeometry(200, 200, 640, 400);
            if (fixedWidth)
                window.setFixedWidth(640);
            if (fixedHeight)
                window.setFixedHeight(400);
            QWidget title(&window);
            title.setGeometry(40, 20, 500, 60);
            QWidget excluded(&title);
            excluded.setGeometry(160, 10, 80, 40);
            QWK::WidgetChrome::of(&window);
            QWK::WidgetChrome::setRole(&title, WindowChrome::Caption);
            QWK::WidgetChrome::setRole(&excluded, WindowChrome::Interactive);
            window.show();
            return serveFixture(window.windowHandle());
        }
#endif
#ifdef TEST_QUICK
        if (kind == u"quick-transform"_s) {
            const auto parts = constraint.split(u'-');
            if (parts.size() != 3)
                return 2;
            QQuickWindow window;
            window.setGeometry(200, 200, 640, 400);
            QQmlEngine engine;
            QQmlComponent component(&engine);
            component.loadFromModule("QWKHitTest", "TransformFixture");
            std::unique_ptr<QObject> object(component.create());
            auto *root = qobject_cast<QQuickItem *>(object.get());
            if (!root) {
                qWarning() << component.errors();
                return 2;
            }
            root->setParentItem(window.contentItem());
            root->setProperty("transformAncestor", parts.at(1) == u"ancestor"_s);
            root->setProperty("mode", parts.at(2));
            auto *target = root->findChild<QQuickItem *>(u"target"_s);
            auto *background = root->findChild<QQuickItem *>(u"backgroundTitle"_s);
            if (!target || !background || !QWK::QuickChrome::of(&window))
                return 2;
            if (parts.at(0) == u"title"_s) {
                QWK::QuickChrome::setRole(target, WindowChrome::Caption);
            } else {
                QWK::QuickChrome::setRole(background, WindowChrome::Caption);
                QWK::QuickChrome::setRole(target, parts.at(0) == u"button"_s
                                                      ? WindowChrome::Close
                                                      : WindowChrome::Interactive);
            }
            window.show();
            return serveFixture(&window);
        }
        if (kind == u"quick"_s) {
            QQuickWindow window;
            window.setGeometry(200, 200, 640, 400);
            if (fixedWidth) {
                window.setMinimumWidth(640);
                window.setMaximumWidth(640);
            }
            if (fixedHeight) {
                window.setMinimumHeight(400);
                window.setMaximumHeight(400);
            }
            QQuickItem title(window.contentItem());
            title.setPosition(QPointF(40, 20));
            title.setSize(QSizeF(500, 60));
            QQuickItem excluded(&title);
            excluded.setPosition(QPointF(160, 10));
            excluded.setSize(QSizeF(80, 40));
            QQuickItem close(&title);
            close.setPosition(QPointF(320, 10));
            close.setSize(QSizeF(80, 40));
            QWK::QuickChrome::setRole(&close, WindowChrome::Close);
            QQuickItem overlay(window.contentItem());
            overlay.setPosition(QPointF(400, 30));
            overlay.setSize(QSizeF(40, 40));
            overlay.setAcceptedMouseButtons(Qt::LeftButton);
            QWK::QuickChrome::of(&window);
            QWK::QuickChrome::setRole(&title, WindowChrome::Caption);
            QWK::QuickChrome::setRole(&excluded, WindowChrome::Interactive);
            window.show();
            return serveFixture(&window);
        }
#endif
        return 2;
    }
}

class WindowHitTest final : public QObject {
    Q_OBJECT
public:
    WindowHitTest() = default;
    ~WindowHitTest() override;

private:
    QProcess fixture;
    HWND hwnd = nullptr;
    qreal dpr = 1;
    bool borders = false;

    void addRows(bool onlySingleAxis) {
        QTest::addColumn<QString>("kind");
        QTest::addColumn<QString>("constraint");
        QStringList kinds;
#ifdef TEST_WIDGETS
        kinds << u"widgets"_s;
#endif
#ifdef TEST_QUICK
        kinds << u"quick"_s;
#endif
        QStringList constraints = {u"width"_s, u"height"_s};
        if (!onlySingleAxis)
            constraints << u"both"_s << u"none"_s;
        for (const auto &kind : std::as_const(kinds)) {
            for (const auto &constraint : std::as_const(constraints)) {
                const auto name = (kind + u'-' + constraint).toUtf8();
                QTest::newRow(name.constData()) << kind << constraint;
            }
        }
    }

    void startFixture(const QString &kind, const QString &constraint) {
        fixture.start(QCoreApplication::applicationFilePath(), {u"--fixture"_s, kind, constraint});
        QVERIFY2(fixture.waitForStarted(5000), qUtf8Printable(fixture.errorString()));
        QTRY_VERIFY_WITH_TIMEOUT(fixture.canReadLine(), 7000);
        QJsonParseError parseError;
        const auto document = QJsonDocument::fromJson(fixture.readLine(), &parseError);
        QVERIFY2(parseError.error == QJsonParseError::NoError && document.isObject(),
                 qUtf8Printable(parseError.errorString()));
        const auto info = document.object();
        QCOMPARE(info.value(u"backend"_s).toString(), u"win32"_s);
        QCOMPARE(info.value(u"fixedWidth"_s).toBool(),
                 constraint == u"width"_s || constraint == u"both"_s);
        QCOMPARE(info.value(u"fixedHeight"_s).toBool(),
                 constraint == u"height"_s || constraint == u"both"_s);
        // The fixture runs the same executable, therefore the switch of the build applies.
        borders = kSystemBorders;
        dpr = info.value(u"dpr"_s).toDouble();
        QVERIFY(dpr > 0);
        hwnd = reinterpret_cast<HWND>(info.value(u"hwnd"_s).toString().toULongLong());
        QVERIFY(::IsWindow(hwnd));
        QVERIFY(::IsWindowVisible(hwnd));
        DWORD pid = 0;
        QVERIFY(::GetWindowThreadProcessId(hwnd, &pid));
        QCOMPARE(quint64(pid), quint64(fixture.processId()));
    }

    void checkHit(POINT screenPoint, LRESULT expected, const char *location) {
        QVERIFY2(screenPoint.x >= -32768 && screenPoint.x <= 32767 && screenPoint.y >= -32768 &&
                     screenPoint.y <= 32767,
                 "Screen coordinates must fit WM_NCHITTEST's signed 16-bit fields");
        DWORD_PTR result = 0;
        QVERIFY2(
            ::SendMessageTimeoutW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(screenPoint.x, screenPoint.y),
                                  SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT, 1000, &result),
            "WM_NCHITTEST failed or timed out");
        const auto message = u"%1: expected %2, got %3"_s.arg(QString::fromUtf8(location))
                                 .arg(expected)
                                 .arg(LRESULT(result));
        QVERIFY2(LRESULT(result) == expected, qUtf8Printable(message));
    }

    void checkClientPoint(int x, int y, LRESULT expected, const char *location) {
        POINT point = {qRound(x * dpr), qRound(y * dpr)};
        QVERIFY(::ClientToScreen(hwnd, &point));
        checkHit(point, expected, location);
    }

private Q_SLOTS:
    void initTestCase() {
        QWK::Win32HitTest hit = {
            {2,   2  },
            {100, 100},
            false, false
        };
        QCOMPARE(hit.buttonHit(HTCLOSE, true), HTCLOSE);
        hit.point = {98, 2};
        QCOMPARE(hit.buttonHit(HTCLOSE, true), HTRIGHT);
        hit.point = {9, 1};
        hit.size = {10, 10};
        QCOMPARE(hit.clientHit(WindowChrome::Interactive, 8, false, {}), HTTOPRIGHT);
        QCOMPARE(QGuiApplication::platformName(), u"windows"_s);
        qInfo() << "Qt" << qVersion() << "system borders"
                << bool(QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS));
    }

    void cleanup() {
        bool closedNormally = true;
        bool stopped = true;
        if (fixture.state() != QProcess::NotRunning) {
            if (hwnd)
                ::PostMessageW(hwnd, WM_CLOSE, 0, 0);
            if (!fixture.waitForFinished(3000)) {
                closedNormally = false;
                fixture.kill();
                stopped = fixture.waitForFinished(3000);
            }
        }
        hwnd = nullptr;
        const auto errors = fixture.readAllStandardError();
        if (!errors.isEmpty())
            qInfo().noquote() << errors;
        QVERIFY(stopped);
        QVERIFY2(closedNormally, "Fixture did not close normally");
        QCOMPARE(fixture.exitStatus(), QProcess::NormalExit);
        QCOMPARE(fixture.exitCode(), 0);
    }

    void titleBarAndClient_data() {
        addRows(false);
    }
    void titleBarAndClient() {
        QFETCH(QString, kind);
        QFETCH(QString, constraint);
        startFixture(kind, constraint);
        if (QTest::currentTestFailed())
            return;
        // These points are defined by the fixture layout, not production hit-test helpers.
        checkClientPoint(100, 50, HTCAPTION, "title bar");
        checkClientPoint(230, 50, HTCLIENT, "excluded control");
#ifdef TEST_QUICK
        if (kind == u"quick"_s) {
            checkClientPoint(380, 50, HTCLOSE, "exposed close button");
            checkClientPoint(420, 50, HTCLIENT, "mouse receiver over close button");
        }
#endif
        checkClientPoint(300, 200, HTCLIENT, "content");
    }

    void resizeEdges_data() {
        addRows(true);
    }
    void resizeEdges() {
        QFETCH(QString, kind);
        QFETCH(QString, constraint);
        startFixture(kind, constraint);
        if (QTest::currentTestFailed())
            return;
        RECT frame = {};
        RECT client = {};
        POINT origin = {0, 0};
        QVERIFY(::GetWindowRect(hwnd, &frame));
        QVERIFY(::GetClientRect(hwnd, &client));
        QVERIFY(::ClientToScreen(hwnd, &origin));
        const LONG left = frame.left + 1;
        const LONG right = frame.right - 1;
        const LONG top = origin.y + 1;
        const LONG bottom = frame.bottom - 1;
        const LONG midX = origin.x + client.right / 2;
        const LONG midY = origin.y + client.bottom / 2;
        const bool fixedWidth = constraint == u"width"_s;
        const auto fixedBorder = borders ? HTBORDER : HTCLIENT;
        checkHit({left, midY}, fixedWidth ? fixedBorder : HTLEFT, "left");
        checkHit({right, midY}, fixedWidth ? fixedBorder : HTRIGHT, "right");
        checkHit({midX, top}, fixedWidth ? HTTOP : HTCLIENT, "top");
        checkHit({midX, bottom}, fixedWidth ? HTBOTTOM : fixedBorder, "bottom");
        checkHit({left, top}, fixedWidth ? HTTOP : HTLEFT, "top left");
        checkHit({right, top}, fixedWidth ? HTTOP : HTRIGHT, "top right");
        checkHit({left, bottom}, fixedWidth ? HTBOTTOM : HTLEFT, "bottom left");
        checkHit({right, bottom}, fixedWidth ? HTBOTTOM : HTRIGHT, "bottom right");
    }

#ifdef TEST_QUICK
    void quickTransforms_data() {
        QTest::addColumn<QString>("scenario");
        for (const auto *role : {"title", "excluded", "button"}) {
            for (const auto *owner : {"item", "ancestor"}) {
                for (const auto *mode : {"scale", "shrink", "rotation", "matrix", "zero"}) {
                    const auto name = u"%1-%2-%3"_s.arg(role, owner, mode);
                    QTest::newRow(qUtf8Printable(name)) << name;
                }
            }
        }
    }

    void quickTransforms() {
        QFETCH(QString, scenario);
        startFixture(u"quick-transform"_s, scenario);
        if (QTest::currentTestFailed())
            return;
        const auto parts = scenario.split(u'-');
        const auto role = parts.at(0);
        const auto mode = parts.at(2);
        const LRESULT inside = role == u"title"_s    ? HTCAPTION
                               : role == u"button"_s ? HTCLOSE
                                                     : HTCLIENT;
        const LRESULT outside = role == u"title"_s ? HTCLIENT : HTCAPTION;
        /*
         * Coordinates are calculated from the fixture's simple geometry, independently
         * of QQuickItem mapping or production hit-test helpers.
         */
        if (mode == u"scale"_s) {
            checkClientPoint(450, 200, inside, "scaled interior");
            checkClientPoint(520, 200, outside, "outside scaled item");
        } else if (mode == u"shrink"_s) {
            checkClientPoint(325, 170, inside, "shrunk interior");
            checkClientPoint(375, 180, outside, "outside shrunk item");
        } else if (mode == u"rotation"_s) {
            checkClientPoint(350, 220, inside, "rotated interior");
            checkClientPoint(305, 240, outside, "empty corner within rotated bounding box");
            checkClientPoint(380, 170, outside, "old unrotated footprint");
        } else if (mode == u"matrix"_s) {
            checkClientPoint(450, 170, inside, "nonuniform transform interior");
            checkClientPoint(350, 190, outside, "outside nonuniform transform");
        } else {
            checkClientPoint(310, 170, outside, "zero scale has no hit area");
        }
    }
#endif

private:
    Q_DISABLE_COPY_MOVE(WindowHitTest)
};

WindowHitTest::~WindowHitTest() = default;

int main(int argc, char **argv) {
#ifdef TEST_WIDGETS
    QApplication app(argc, argv);
#else
    QGuiApplication app(argc, argv);
#endif
    const auto args = app.arguments();
    if (args.size() == 4 && args.at(1) == u"--fixture"_s)
        return runFixture(args.at(2), args.at(3));
    WindowHitTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_win32hittest.moc"
