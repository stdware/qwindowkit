// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#include <QtCore/QPointer>
#include <QtGui/QCursor>
#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtTest/QTest>
#include <QWKCore/private/systemwindow_p.h>

namespace {
    // Installed before a manipulator. Qt calls the most recently installed filter first,
    // therefore this filter observes exactly the events that the manipulator passes on.
    class PassedEvents : public QObject {
    public:
        explicit PassedEvents(QWindow *window) {
            window->installEventFilter(this);
        }
        QList<QEvent::Type> types;

    protected:
        // Creating a manipulator sends ChildAdded to the window, which is not of interest.
        bool eventFilter(QObject *, QEvent *event) override {
            if (dynamic_cast<QMouseEvent *>(event) || event->type() == QEvent::User)
                types.append(event->type());
            return false;
        }
    };

    // The manipulators read QCursor::pos() at construction. Expected geometry is derived from
    // the cursor position read immediately before construction, not from a fixed screen point.
    void sendMouse(QWindow *window, QEvent::Type type, const QPoint &global) {
        const Qt::MouseButtons buttons =
            type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton;
        const Qt::MouseButton button = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
        QMouseEvent event(type, QPointF(5, 5), QPointF(5, 5), QPointF(global), button, buttons,
                          Qt::NoModifier);
        QCoreApplication::sendEvent(window, &event);
    }

    // Returns the window y coordinate after a release. The release keeps the grab point, the
    // cursor offset within the window at the start of the drag, at least 16 pixels inside the
    // available area of the screen. The tests keep the grab point horizontally inside that area.
    int reachableY(const QWindow &window, int y, const QPoint &cursor, const QPoint &origin) {
        const int grabY = qBound(0, cursor.y() - origin.y(), window.height() - 1);
        return qMax(y, window.screen()->availableGeometry().top() + 16 - grabY);
    }

    template <typename T>
    int childCount(QWindow *window) {
        int count = 0;
        for (auto child : window->children())
            count += dynamic_cast<T *>(child) ? 1 : 0;
        return count;
    }
}

class SystemWindowTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void moveFollowsCursorAndKeepsGrabReachableOnRelease() {
        QWindow window;
        window.setGeometry(100, 200, 300, 150);
        PassedEvents passed(&window);
        const QPoint cursor = QCursor::pos();
        QPointer<QObject> manipulator = new QWK::WindowMoveManipulator(&window);
        QCOMPARE(manipulator->parent(), &window);

        sendMouse(&window, QEvent::MouseMove, cursor + QPoint(30, 40));
        QCOMPARE(window.position(), QPoint(130, 240));
        sendMouse(&window, QEvent::MouseMove, cursor + QPoint(-20, -250));
        QCOMPARE(window.position(), QPoint(80, -50));
        QCOMPARE(window.size(), QSize(300, 150));
        QVERIFY(passed.types.isEmpty()); // Moves are consumed while dragging.

        sendMouse(&window, QEvent::MouseButtonRelease, cursor + QPoint(-20, -250));
        // A title bar above the screen is unreachable. The release moves it back down.
        const QPoint released(80, reachableY(window, -50, cursor, QPoint(100, 200)));
        QVERIFY(released.y() > -50);
        QCOMPARE(window.position(), released);
        QCOMPARE(passed.types, QList<QEvent::Type>({QEvent::MouseButtonRelease}));

        // The operation is complete: later moves reach the window unfiltered.
        sendMouse(&window, QEvent::MouseMove, cursor + QPoint(500, 500));
        QCOMPARE(passed.types.last(), QEvent::MouseMove);
        QCOMPARE(window.position(), released);
        QVERIFY(manipulator);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!manipulator);
    }

    void releaseKeepsGrabPointReachable() {
        QWindow window;
        window.setGeometry(100, 200, 300, 150);
        const QPoint cursor = QCursor::pos();
        std::ignore = new QWK::WindowMoveManipulator(&window);
        sendMouse(&window, QEvent::MouseMove, cursor + QPoint(5, -200));
        sendMouse(&window, QEvent::MouseButtonRelease, cursor + QPoint(5, -200));
        QCOMPARE(window.position(), QPoint(105, reachableY(window, 0, cursor, QPoint(100, 200))));

        // A reachable position remains unchanged.
        window.setPosition(110, 120);
        const QPoint second = QCursor::pos();
        std::ignore = new QWK::WindowMoveManipulator(&window);
        sendMouse(&window, QEvent::MouseMove, second + QPoint(1, 2));
        sendMouse(&window, QEvent::MouseButtonRelease, second + QPoint(1, 2));
        QCOMPARE(window.position(), QPoint(111, 122));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(childCount<QWK::WindowMoveManipulator>(&window), 0);
    }

    void unrelatedEventsDoNotMove() {
        QWindow window;
        window.setGeometry(100, 200, 300, 150);
        PassedEvents passed(&window);
        std::ignore = new QWK::WindowMoveManipulator(&window);
        QEvent event(QEvent::User);
        QCoreApplication::sendEvent(&window, &event);
        QCOMPARE(passed.types, QList<QEvent::Type>({QEvent::User}));
        QCOMPARE(window.position(), QPoint(100, 200));
    }

    void resizeMovesSelectedEdges_data() {
        QTest::addColumn<int>("edges");
        QTest::addColumn<QRect>("expected");
        // Initial geometry (100, 200, 300x150), cursor delta (20, 10).
        QTest::newRow("left") << int(Qt::LeftEdge) << QRect(120, 200, 280, 150);
        QTest::newRow("right") << int(Qt::RightEdge) << QRect(100, 200, 320, 150);
        QTest::newRow("top") << int(Qt::TopEdge) << QRect(100, 210, 300, 140);
        QTest::newRow("bottom") << int(Qt::BottomEdge) << QRect(100, 200, 300, 160);
        QTest::newRow("top-left") << int(Qt::TopEdge | Qt::LeftEdge) << QRect(120, 210, 280, 140);
        QTest::newRow("top-right") << int(Qt::TopEdge | Qt::RightEdge) << QRect(100, 210, 320, 140);
        QTest::newRow("bottom-left")
            << int(Qt::BottomEdge | Qt::LeftEdge) << QRect(120, 200, 280, 160);
        QTest::newRow("bottom-right")
            << int(Qt::BottomEdge | Qt::RightEdge) << QRect(100, 200, 320, 160);
    }

    void resizeMovesSelectedEdges() {
        QFETCH(int, edges);
        QFETCH(QRect, expected);
        QWindow window;
        window.setGeometry(100, 200, 300, 150);
        PassedEvents passed(&window);
        const QPoint cursor = QCursor::pos();
        QPointer<QObject> manipulator = new QWK::WindowResizeManipulator(&window, Qt::Edges(edges));
        sendMouse(&window, QEvent::MouseMove, cursor + QPoint(5, 5));
        // Each move is relative to the initial geometry, not to the previous move.
        sendMouse(&window, QEvent::MouseMove, cursor + QPoint(20, 10));
        QCOMPARE(window.geometry(), expected);
        QVERIFY(passed.types.isEmpty());

        sendMouse(&window, QEvent::MouseButtonRelease, cursor + QPoint(20, 10));
        QCOMPARE(window.geometry(), expected);
        sendMouse(&window, QEvent::MouseMove, cursor + QPoint(90, 90));
        QCOMPARE(passed.types,
                 QList<QEvent::Type>({QEvent::MouseButtonRelease, QEvent::MouseMove}));
        QCOMPARE(window.geometry(), expected);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!manipulator);
    }

    // Hidden windows have no platform window, therefore both system requests fail and the
    // platform-specific fallback policy of systemwindow_p.h becomes observable.
    void failedSystemRequestsUsePlatformFallback() {
        QWindow window;
        window.setGeometry(100, 200, 300, 150);
        QWK::startSystemMove(&window);
        QWK::startSystemResize(&window, Qt::LeftEdge);
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
        const int expectedMove = 1;
        const int expectedResize = 1;
#elif defined(Q_OS_LINUX)
        const int expectedMove = 1;
        const int expectedResize = 1;
#elif defined(Q_OS_MACOS)
        const int expectedMove = 0;
        const int expectedResize = 1;
#else
        const int expectedMove = 0;
        const int expectedResize = 0;
#endif
        QCOMPARE(childCount<QWK::WindowMoveManipulator>(&window), expectedMove);
        QCOMPARE(childCount<QWK::WindowResizeManipulator>(&window), expectedResize);
    }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    SystemWindowTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_systemwindow.moc"
