// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#include <limits>

#include <QtTest/QTest>
#include <QWKCore/private/abstractwindowcontext_p.h>
#include <QWKCore/private/qwkglobal_p.h>
#ifdef TEST_WIDGETS
#  include <QtGui/QMouseEvent>
#  include <QtWidgets/QApplication>
#  include <QtWidgets/QWidget>
#  include <QWKWidgets/private/widgetitemdelegate_p.h>
extern Q_DECL_IMPORT QWidget *qt_button_down;
#else
#  include <QtGui/QGuiApplication>
#endif
#ifdef TEST_QUICK
#  include <QtQuick/QQuickItem>
#  include <QtQuick/QQuickWindow>
#  include <QWKQuick/private/quickitemdelegate_p.h>
#endif

namespace {
    class Context : public QWK::AbstractWindowContext {
    public:
        QList<QPair<WId, WId>> handles;

    protected:
        void winIdChanged(WId id, WId oldId) override {
            handles.append(qMakePair(id, oldId));
        }
    };

#ifdef TEST_WIDGETS
    class EventRecorder : public QObject {
    public:
        QList<QEvent::Type> types;
        QPoint position;
        Qt::MouseButton button = Qt::NoButton;

    protected:
        // Only mouse events: widget construction also posts unrelated events.
        bool eventFilter(QObject *, QEvent *event) override {
            if (!dynamic_cast<QMouseEvent *>(event))
                return false;
            types.append(event->type());
            if (event->type() == QEvent::MouseButtonRelease) {
                auto me = static_cast<QMouseEvent *>(event);
                position = QWK::getMouseEventScenePos(me);
                button = me->button();
            }
            return false;
        }
    };
#endif
}

class ItemDelegatesTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void initTestCase() {
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("offscreen"));
    }

#ifdef TEST_WIDGETS
    void widgetItemQueries() {
        QWK::WidgetItemDelegate delegate;
        QWidget top;
        top.resize(400, 300);
        auto container = new QWidget(&top);
        container->setGeometry(5, 7, 200, 100);
        auto item = new QWidget(container);
        item->setGeometry(10, 20, 30, 40);

        QCOMPARE(delegate.mapGeometryToScene(item), QRect(15, 27, 30, 40));
        QCOMPARE(delegate.mapGeometryToScene(container), QRect(5, 7, 200, 100));
        QVERIFY(delegate.isEnabled(item));
        container->setEnabled(false);
        QVERIFY(!delegate.isEnabled(item)); // Effective state, including ancestors.
        container->setEnabled(true);

        QVERIFY(!delegate.isVisible(item)); // The top-level widget is not shown yet.
        top.show();
        QVERIFY(delegate.isVisible(item));
        item->hide();
        QVERIFY(!delegate.isVisible(item));

        QVERIFY(top.windowHandle());
        QCOMPARE(delegate.window(&top), top.windowHandle());
        QCOMPARE(delegate.hostWindow(&top), top.windowHandle());
        QVERIFY(!delegate.window(item)); // Child widgets have no window handle of their own.
    }

    void widgetHostState() {
        QWK::WidgetItemDelegate delegate;
        QWidget top;
        delegate.setGeometry(&top, QRect(30, 40, 250, 150));
        QCOMPARE(delegate.getGeometry(&top), QRect(30, 40, 250, 150));
        QCOMPARE(top.geometry(), QRect(30, 40, 250, 150));

        const Qt::WindowFlags flags = Qt::Window | Qt::WindowCloseButtonHint;
        delegate.setWindowFlags(&top, flags);
        QCOMPARE(delegate.getWindowFlags(&top), top.windowFlags());
        QVERIFY(delegate.getWindowFlags(&top).testFlag(Qt::WindowCloseButtonHint));

        delegate.setWindowState(&top, Qt::WindowMaximized);
        QCOMPARE(delegate.getWindowState(&top), Qt::WindowStates(Qt::WindowMaximized));
        QCOMPARE(top.windowState(), Qt::WindowStates(Qt::WindowMaximized));
        delegate.setWindowState(&top, Qt::WindowNoState);
        QCOMPARE(delegate.getWindowState(&top), Qt::WindowStates(Qt::WindowNoState));

        delegate.setWindowVisible(&top, true);
        QVERIFY(top.isVisible());
        delegate.setWindowVisible(&top, false);
        QVERIFY(!top.isVisible());
        QVERIFY(!delegate.isWindowActive(&top));
    }

    void widgetCursorAndStacking() {
        QWK::WidgetItemDelegate delegate;
        QWidget top;
        delegate.setCursorShape(&top, Qt::SizeHorCursor);
        QVERIFY(top.testAttribute(Qt::WA_SetCursor));
        QCOMPARE(top.cursor().shape(), Qt::SizeHorCursor);
        // QWidget::unsetCursor() keeps WA_SetCursor on windows; the shape returns to the arrow.
        delegate.restoreCursorShape(&top);
        QCOMPARE(top.cursor().shape(), Qt::ArrowCursor);

        auto lower = new QWidget(&top);
        auto upper = new QWidget(&top);
        QCOMPARE(top.children().last(), upper);
        delegate.bringWindowToTop(lower);
        QCOMPARE(top.children().last(), lower);
    }

    void widgetHandleChangesNotifyContext() {
        QWidget top;
        Context context;
        context.setup(&top, new QWK::WidgetItemDelegate());
        QVERIFY(context.handles.isEmpty());
        const WId id = top.winId(); // Creates the native window and sends WinIdChange.
        QVERIFY(id != 0);
        QCOMPARE(context.windowId(), id);
        QCOMPARE(context.handles, (QList<QPair<WId, WId>>{
                                      {id, 0}
        }));
        QCOMPARE(context.window(), top.windowHandle());
    }

    void widgetGrabbedControlRelease() {
        QWK::WidgetItemDelegate delegate;
        QWidget top;
        auto button = new QWidget(&top);
        EventRecorder recorder;
        button->installEventFilter(&recorder);

        qt_button_down = nullptr;
        delegate.resetQtGrabbedControl(&top);
        QCoreApplication::sendPostedEvents(button);
        QVERIFY(recorder.types.isEmpty());

        qt_button_down = button;
        delegate.resetQtGrabbedControl(&top);
        QVERIFY(!qt_button_down);
        QVERIFY(recorder.types.isEmpty()); // The release is posted, not sent.
        QCoreApplication::sendPostedEvents(button);
        QCOMPARE(recorder.types, QList<QEvent::Type>({QEvent::MouseButtonRelease}));
        QCOMPARE(recorder.button, Qt::LeftButton);
        // The position is outside every widget, therefore the release activates no control.
        const int lowest = std::numeric_limits<int>::lowest();
        QCOMPARE(recorder.position, QPoint(lowest, lowest));
    }
#endif

#ifdef TEST_QUICK
    void quickItemQueries() {
        QWK::QuickItemDelegate delegate;
        QQuickWindow window;
        window.resize(400, 300);
        QQuickItem container(window.contentItem());
        container.setPosition(QPointF(5, 7));
        container.setSize(QSizeF(200, 100));
        QQuickItem item(&container);
        item.setPosition(QPointF(10, 20));
        item.setSize(QSizeF(30, 40));

        QCOMPARE(delegate.mapGeometryToScene(&item), QRect(15, 27, 30, 40));
        QCOMPARE(delegate.window(&item), &window);
        QCOMPARE(delegate.hostWindow(&window), &window);

        QVERIFY(delegate.isEnabled(&item));
        container.setEnabled(false);
        QVERIFY(!delegate.isEnabled(&item));
        container.setEnabled(true);
        QVERIFY(delegate.isVisible(&item));
        container.setVisible(false);
        QVERIFY(!delegate.isVisible(&item));

        QQuickItem detached;
        QVERIFY(!delegate.window(&detached));
    }

    void quickHostState() {
        QWK::QuickItemDelegate delegate;
        QQuickWindow window;
        delegate.setGeometry(&window, QRect(30, 40, 250, 150));
        QCOMPARE(delegate.getGeometry(&window), QRect(30, 40, 250, 150));

        const Qt::WindowFlags flags = Qt::Window | Qt::WindowCloseButtonHint;
        delegate.setWindowFlags(&window, flags);
        QCOMPARE(delegate.getWindowFlags(&window), flags);
        QCOMPARE(window.flags(), flags);

        delegate.setWindowState(&window, Qt::WindowMaximized);
        QCOMPARE(delegate.getWindowState(&window), Qt::WindowStates(Qt::WindowMaximized));
        delegate.setWindowState(&window, Qt::WindowNoState);
        QCOMPARE(delegate.getWindowState(&window), Qt::WindowStates(Qt::WindowNoState));

        delegate.setCursorShape(&window, Qt::SizeVerCursor);
        QCOMPARE(window.cursor().shape(), Qt::SizeVerCursor);
        delegate.restoreCursorShape(&window);
        QCOMPARE(window.cursor().shape(), Qt::ArrowCursor);

        delegate.setWindowVisible(&window, true);
        QVERIFY(window.isVisible());
        delegate.bringWindowToTop(&window);
        delegate.setWindowVisible(&window, false);
        QVERIFY(!window.isVisible());
        QVERIFY(!delegate.isWindowActive(&window));
    }

    void quickHandleChangesNotifyContext() {
        QQuickWindow window;
        Context context;
        context.setup(&window, new QWK::QuickItemDelegate());
        QCOMPARE(context.window(), &window);
        window.create();
        QVERIFY(window.winId() != 0);
        QCOMPARE(context.handles, (QList<QPair<WId, WId>>{
                                      {window.winId(), 0}
        }));
    }
#endif
};

int main(int argc, char **argv) {
#ifdef TEST_WIDGETS
    QApplication app(argc, argv);
#else
    QGuiApplication app(argc, argv);
#endif
    ItemDelegatesTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_itemdelegates.moc"
