/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QGuiApplication>
#include <QtCore/QPointer>
#include <QtTest/QTest>
#include <QWKCore/private/systemwindow_p.h>

#include "../shared/draginput.h"

namespace {
    class Window final : public QWindow {
        Q_OBJECT
    public:
        Window() {
            setFlags(Qt::Window | Qt::FramelessWindowHint);
            resize(300, 200);
            setPosition(initial);
        }

        // Deterministic input without access to the desktop pointer.
        static constexpr QPoint initialCursor{700, 500};
        static constexpr QPoint initial = initialCursor - QPoint(100, 20);

        void drag(QEvent::Type type, QPoint destination) {
            QwkTest::sendDragEvent(this, type, initialCursor + destination - initial);
        }
        ~Window() override;

        int moves = 0, releases = 0;
        bool event(QEvent *event) override {
            if (event->type() == QEvent::MouseMove)
                ++moves;
            if (event->type() == QEvent::MouseButtonRelease)
                ++releases;
            return QWindow::event(event);
        }

    private:
        Q_DISABLE_COPY_MOVE(Window)
    };

    Window::~Window() = default;

    class Manipulator final : public QWK::WindowMoveManipulator {
        Q_OBJECT
    public:
        ~Manipulator() override;

        using WindowMoveManipulator::WindowMoveManipulator;
        QList<QRect> areas;
        mutable int queries = 0;

    protected:
        QList<QRect> availableScreenGeometries() const override {
            ++queries;
            return areas;
        }

    private:
        Q_DISABLE_COPY_MOVE(Manipulator)
    };

    Manipulator::~Manipulator() = default;

}

class WindowMoveTest final : public QObject {
    Q_OBJECT
public:
    WindowMoveTest() = default;
    ~WindowMoveTest() override;

private Q_SLOTS:
    void manualDrag_data() {
        QTest::addColumn<QPoint>("destination");
        QTest::addColumn<QPoint>("expected");
        QTest::addColumn<QList<QRect>>("areas");
        const QRect origin(0, 0, 1000, 800), above(0, -900, 1000, 800), left(-1200, 0, 1000, 800);
        QTest::newRow("upper-screen")
            << QPoint(100, -700) << QPoint(100, -700) << QList<QRect>{origin, above};
        QTest::newRow("left-screen")
            << QPoint(-1000, 100) << QPoint(-1000, 100) << QList<QRect>{origin, left};
        QTest::newRow("gap") << QPoint(100, -80) << QPoint(100, -137)
                             << QList<QRect>{origin, above};
        QTest::newRow("offscreen") << QPoint(900, 790) << QPoint(883, 763) << QList<QRect>{origin};
        QTest::newRow("screen-removed-during-drag")
            << QPoint(100, -700) << QPoint(100, -4) << QList<QRect>{origin};
        QTest::newRow("no-screens") << QPoint(100, -700) << QPoint(100, -700) << QList<QRect>{};
    }

    void manualDrag() {
        QFETCH(QPoint, destination);
        QFETCH(QPoint, expected);
        QFETCH(QList<QRect>, areas);
        Window window;
        auto manipulator = new Manipulator(&window, Window::initialCursor);
        QPointer<Manipulator> guard(manipulator);
        manipulator->areas = {QRect(0, -900, 1000, 800)};
        window.drag(QEvent::MouseMove, destination);
        QCOMPARE(window.position(), destination);
        QCOMPARE(window.moves, 0); // The production filter consumed the move.
        QCOMPARE(manipulator->queries, 0);
        // Changes of the screens and the work area are read at the release.
        manipulator->areas = areas;
        window.drag(QEvent::MouseButtonRelease, destination);
        QCOMPARE(window.position(), expected);
        QCOMPARE(window.releases, 1); // Release still reaches the window.
        QCOMPARE(manipulator->queries, 1);
        window.drag(QEvent::MouseMove, Window::initial + QPoint(600, 600));
        QCOMPARE(window.position(), expected);
        QCOMPARE(window.moves, 1); // A completed filter does not intercept input.
        window.drag(QEvent::MouseButtonRelease, Window::initial);
        QCOMPARE(manipulator->queries, 1);
        QCOMPARE(window.releases, 2);
        QCoreApplication::sendPostedEvents(manipulator, QEvent::DeferredDelete);
        QVERIFY(guard.isNull());
    }

    void realScreenProvider() {
        Window window;
        QVERIFY(window.screen());
        const QRect available = window.screen()->availableGeometry();
        QVERIFY(available.width() > 200 && available.height() > 100);
        auto manipulator = new QWK::WindowMoveManipulator(&window, Window::initialCursor);
        QPointer<QObject> guard(manipulator);
        const QPoint destination = available.topLeft() + QPoint(30, 30);
        window.drag(QEvent::MouseMove, destination);
        window.drag(QEvent::MouseButtonRelease, destination);
        QCOMPARE(window.position(), destination);
        QCOMPARE(window.releases, 1);
        QCoreApplication::sendPostedEvents(manipulator, QEvent::DeferredDelete);
        QVERIFY(guard.isNull());
    }

    void destructionDuringDrag() {
        auto window = new Window;
        QPointer<QObject> manipulator = new Manipulator(window);
        delete window;
        QVERIFY(manipulator.isNull());
    }

private:
    Q_DISABLE_COPY_MOVE(WindowMoveTest)
};

WindowMoveTest::~WindowMoveTest() = default;

QTEST_MAIN(WindowMoveTest)
#include "tst_windowmove.moc"
