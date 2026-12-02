// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#include <functional>
#include <limits>
#include <memory>

#include <QtTest/QTest>
#include <QWKCore/private/abstractwindowcontext_p.h>
#include <QWKCore/private/qwkglobal_p.h>
#ifdef TEST_WIDGETS
#  include <QtGui/QMouseEvent>
#  include <QtWidgets/QApplication>
#  include <QtWidgets/QGraphicsOpacityEffect>
#  include <QtWidgets/QWidget>
#  include <QWKWidgets/private/widgetitemdelegate_p.h>
extern Q_DECL_IMPORT QWidget *qt_button_down;
#else
#  include <QtGui/QGuiApplication>
#endif
#ifdef TEST_QUICK
#  include <QtQml/QQmlComponent>
#  include <QtQml/QQmlEngine>
#  include <QtQuick/QQuickItem>
#  include <QtQuick/QQuickWindow>
#  include <QWKQuick/private/quickitemdelegate_p.h>
#endif

namespace {
    class Context : public QWK::AbstractWindowContext {
    public:
        QList<QPair<WId, WId>> handles;
        // A later WinIdChange of the same native window then reports a changed handle.
        void forgetRecordedId() {
            m_windowId = 0;
        }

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
        QCOMPARE(delegate.hostWindow(&top), top.windowHandle());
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

    // Qt continues the delivery to the receiver unless the filter consumes the event, therefore
    // the filter consumes it if a callback deleted the receiver.
    void widgetReceiverDeletedDuringWinIdChange() {
        class Observer : public QWK::SharedEventFilter {
        public:
            std::function<void()> action;
            int notifications = 0;

        protected:
            bool sharedEventFilter(QObject *, QEvent *event) override {
                if (event->type() == QEvent::WinIdChange) {
                    ++notifications;
                    action();
                }
                return false;
            }
        };

        auto widget = std::make_unique<QWidget>();
        Context context;
        context.setup(widget.get(), new QWK::WidgetItemDelegate());
        QVERIFY(widget->winId() != 0);
        Observer observer;
        observer.action = [&] {
            if (widget)
                delete widget.release();
        };
        context.installSharedEventFilter(&observer);
        // Deleting a QWidget from inside QWidget::create() is unsupported, therefore the event
        // is sent explicitly.
        context.forgetRecordedId();
        QEvent event(QEvent::WinIdChange);
        QVERIFY(QCoreApplication::sendEvent(widget.get(), &event));
        QVERIFY(!widget);
        // The destructor of the widget destroys the native window, which sends a nested
        // WinIdChange with a null handle.
        QCOMPARE(observer.notifications, 2);
        QCOMPARE(context.handles.last().first, WId(0));
        context.removeSharedEventFilter(&observer);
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
        QCOMPARE(delegate.hostWindow(&window), &window);

        QVERIFY(delegate.isEnabled(&item));
        container.setEnabled(false);
        QVERIFY(!delegate.isEnabled(&item));
        container.setEnabled(true);
        QVERIFY(delegate.isVisible(&item));
        container.setVisible(false);
        QVERIFY(!delegate.isVisible(&item));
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

    // Hit tests use the full item-to-scene transform: the item properties scale and rotation,
    // the transform list, and the transforms of all ancestors.
    void quickTransformedHitTests() {
        QQuickWindow window;
        window.resize(400, 300);
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick 2.15
            Item {
                width: 400; height: 300
                Item { objectName: "title"; width: 400; height: 300 }
                Item { objectName: "rotated"; x: 100; y: 100; width: 80; height: 20; rotation: 90 }
                Item {
                    objectName: "scaled"; x: 10; y: 200; width: 50; height: 20
                    scale: 2; transformOrigin: Item.TopLeft
                }
                Item {
                    scale: 2; transformOrigin: Item.TopLeft
                    Item { objectName: "nested"; x: 100; y: 10; width: 20; height: 10 }
                }
                Item {
                    objectName: "listed"; x: 300; y: 250; width: 20; height: 20
                    transform: Translate { x: 50 }
                }
                Item { objectName: "collapsed"; x: 20; y: 20; width: 50; height: 50; scale: 0 }
                Item {
                    objectName: "masked"; x: 250; y: 150; width: 100; height: 40
                    containmentMask: maskArea
                    Item { id: maskArea; width: 10; height: 10 }
                }
                Item { objectName: "tilted"; x: 100; y: 100; width: 200; height: 20; rotation: 45 }
            }
        )",
                          QUrl());
        std::unique_ptr<QQuickItem> root(qobject_cast<QQuickItem *>(component.create()));
        QVERIFY2(root, qPrintable(component.errorString()));
        root->setParentItem(window.contentItem());
        const auto item = [&](const char *name) {
            return root->findChild<QQuickItem *>(QString::fromLatin1(name));
        };

        Context context;
        context.setup(&window, new QWK::QuickItemDelegate());
        QVERIFY(context.setTitleBar(item("title")));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Close, item("rotated")));
        for (auto name : {"scaled", "nested", "listed", "collapsed", "masked"})
            QVERIFY(context.setHitTestVisible(item(name), true));

        // The rotated button covers x 130..150 and y 70..150.
        QWK::WindowAgentBase::SystemButton role = QWK::WindowAgentBase::Unknown;
        QVERIFY(context.isInSystemButtons(QPoint(140, 80), &role));
        QCOMPARE(role, QWK::WindowAgentBase::Close);
        QVERIFY(!context.isInSystemButtons(QPoint(105, 110), &role));
        QVERIFY(context.isInTitleBarDraggableArea(QPoint(105, 110)));
        QVERIFY(!context.isInTitleBarDraggableArea(QPoint(140, 80)));

        const QList<QPair<QPoint, bool>> cases = {
            {QPoint(100, 235), false}, // scaled: x 10..110, y 200..240
            {QPoint(115, 235), true},
            {QPoint(230, 35),  false}, // nested: scaled by its parent to x 200..240, y 20..40
            {QPoint(205, 15),  true },
            {QPoint(360, 260), false}, // listed: translated to x 350..370, y 250..270
            {QPoint(310, 260), true },
            {QPoint(60, 60),   true }, // collapsed: scale 0 has no hit area
            {QPoint(30, 30),   true }, // Inside the local rectangle under an identity fallback.
            {QPoint(255, 155), false}, // masked: only the 10x10 mask hits
            {QPoint(300, 170), true },
        };
        for (const auto &c : cases)
            QVERIFY2(context.isInTitleBarDraggableArea(c.first) == c.second,
                     qPrintable(QStringLiteral("(%1, %2)").arg(c.first.x()).arg(c.first.y())));

        // A title bar rotated by 45 degrees about its center (200, 110) runs from the top left
        // to the bottom right. Its scene bounding rectangle, x 122..278 and y 32..188, includes
        // empty top-right and bottom-left corners.
        Context tiltedContext;
        tiltedContext.setup(&window, new QWK::QuickItemDelegate());
        QVERIFY(tiltedContext.setTitleBar(item("tilted")));
        QVERIFY(tiltedContext.isInTitleBarDraggableArea(QPoint(200, 110)));
        QVERIFY(tiltedContext.isInTitleBarDraggableArea(QPoint(235, 145)));
        QVERIFY(!tiltedContext.isInTitleBarDraggableArea(QPoint(270, 45)));

        QWK::QuickItemDelegate delegate;
        QCOMPARE(delegate.mapGeometryToScene(item("rotated")), QRect(130, 70, 20, 80));
        QCOMPARE(delegate.mapGeometryToScene(item("nested")), QRect(200, 20, 40, 20));
    }

    // Hidden and disabled items receive no mouse input, including through an ancestor, and
    // hit tests ignore them.
    void quickIneligibleItemsAreIgnored() {
        QQuickWindow window;
        window.resize(400, 300);
        QQuickItem title(window.contentItem());
        title.setSize(QSizeF(400, 40));
        QQuickItem excluded(&title);
        excluded.setPosition(QPointF(10, 0));
        excluded.setSize(QSizeF(50, 40));
        QQuickItem container(&title);
        container.setPosition(QPointF(100, 0));
        container.setSize(QSizeF(100, 40));
        QQuickItem nested(&container);
        nested.setPosition(QPointF(10, 0));
        nested.setSize(QSizeF(40, 40));
        QQuickItem button(&title);
        button.setPosition(QPointF(300, 0));
        button.setSize(QSizeF(50, 40));

        Context context;
        context.setup(&window, new QWK::QuickItemDelegate());
        QVERIFY(context.setTitleBar(&title));
        QVERIFY(context.setHitTestVisible(&excluded, true));
        QVERIFY(context.setHitTestVisible(&nested, true));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Close, &button));
        const QPoint excludedPoint(20, 10), nestedPoint(120, 10), buttonPoint(320, 10);
        QWK::WindowAgentBase::SystemButton role = QWK::WindowAgentBase::Unknown;
        QVERIFY(!context.isInTitleBarDraggableArea(excludedPoint));
        QVERIFY(!context.isInTitleBarDraggableArea(nestedPoint));
        QVERIFY(context.isInSystemButtons(buttonPoint, &role));

        excluded.setEnabled(false);
        QVERIFY(context.isInTitleBarDraggableArea(excludedPoint));
        excluded.setEnabled(true);
        excluded.setVisible(false);
        QVERIFY(context.isInTitleBarDraggableArea(excludedPoint));
        excluded.setVisible(true);
        QVERIFY(!context.isInTitleBarDraggableArea(excludedPoint));

        container.setEnabled(false);
        QVERIFY(context.isInTitleBarDraggableArea(nestedPoint));
        container.setEnabled(true);
        container.setVisible(false);
        QVERIFY(context.isInTitleBarDraggableArea(nestedPoint));
        container.setVisible(true);
        QVERIFY(!context.isInTitleBarDraggableArea(nestedPoint));

        button.setEnabled(false);
        QVERIFY(!context.isInSystemButtons(buttonPoint, &role));
        QVERIFY(context.isInTitleBarDraggableArea(buttonPoint));
        button.setEnabled(true);
        button.setVisible(false);
        QVERIFY(!context.isInSystemButtons(buttonPoint, &role));
        button.setVisible(true);

        title.setEnabled(false); // Disables every registered item as well.
        QVERIFY(!context.isInTitleBarDraggableArea(QPoint(250, 10)));
        QVERIFY(!context.isInSystemButtons(buttonPoint, &role));
    }

    // Only the part of a control inside the title bar takes part in hit tests. Opacity does not
    // affect hit tests, because Qt Quick delivers input to an item regardless of its opacity.
    void quickOutsideAndTransparentControls() {
        QQuickWindow window;
        window.resize(400, 300);
        QQuickItem title(window.contentItem());
        title.setSize(QSizeF(400, 40));
        QQuickItem overhang(&title); // A child extends past its parent without clipping.
        overhang.setPosition(QPointF(300, 20));
        overhang.setSize(QSizeF(50, 40));
        QQuickItem below(window.contentItem());
        below.setPosition(QPointF(300, 100));
        below.setSize(QSizeF(50, 40));
        QQuickItem faded(&title);
        faded.setPosition(QPointF(10, 0));
        faded.setSize(QSizeF(50, 40));
        faded.setOpacity(0);
        QQuickItem fadedButton(&title);
        fadedButton.setPosition(QPointF(200, 0));
        fadedButton.setSize(QSizeF(50, 40));
        fadedButton.setOpacity(0);

        Context context;
        context.setup(&window, new QWK::QuickItemDelegate());
        QVERIFY(context.setTitleBar(&title));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Close, &overhang));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Minimize, &below));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Maximize, &fadedButton));
        QVERIFY(context.setHitTestVisible(&faded, true));

        QWK::WindowAgentBase::SystemButton role = QWK::WindowAgentBase::Unknown;
        QVERIFY(context.isInSystemButtons(QPoint(320, 30), &role));
        QCOMPARE(role, QWK::WindowAgentBase::Close);
        QVERIFY(!context.isInSystemButtons(QPoint(320, 50), &role));
        QVERIFY(!context.isInSystemButtons(QPoint(320, 110), &role));
        QVERIFY(context.isInSystemButtons(QPoint(210, 10), &role));
        QCOMPARE(role, QWK::WindowAgentBase::Maximize);
        QVERIFY(!context.isInTitleBarDraggableArea(QPoint(20, 10)));
        QVERIFY(context.isInTitleBarDraggableArea(QPoint(100, 10)));

        title.setOpacity(0);
        QVERIFY(context.isInTitleBarDraggableArea(QPoint(100, 10)));
        QVERIFY(context.isInSystemButtons(QPoint(210, 10), &role));
    }
#endif

#ifdef TEST_WIDGETS
    // Qt delivers a point only to a widget that contains it in its own rectangle and mask and
    // in those of every ancestor. Hit tests follow the same rule.
    void widgetClippedAndMaskedHitTests() {
        QWidget window;
        window.resize(400, 300);
        auto title = new QWidget(&window);
        title->setGeometry(0, 0, 400, 40);
        auto container = new QWidget(title);
        container->setGeometry(0, 0, 100, 40);
        auto clipped = new QWidget(container);
        clipped->setGeometry(80, 0, 60, 30); // Extends past the right edge of the container.
        auto masked = new QWidget(title);
        masked->setGeometry(200, 0, 40, 40);
        masked->setMask(QRegion(0, 0, 20, 20));
        window.show();

        // Qt input delivery as reference.
        QCOMPARE(window.childAt(90, 10), clipped);
        QCOMPARE(window.childAt(120, 10), title);
        QCOMPARE(window.childAt(205, 5), masked);
        QCOMPARE(window.childAt(230, 30), title);

        Context context;
        context.setup(&window, new QWK::WidgetItemDelegate());
        QVERIFY(context.setTitleBar(title));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Close, clipped));
        QVERIFY(context.setHitTestVisible(masked, true));

        QWK::WindowAgentBase::SystemButton role = QWK::WindowAgentBase::Unknown;
        QVERIFY(context.isInSystemButtons(QPoint(90, 10), &role));
        QVERIFY(!context.isInSystemButtons(QPoint(120, 10), &role));
        QVERIFY(context.isInTitleBarDraggableArea(QPoint(120, 10)));
        QVERIFY(!context.isInTitleBarDraggableArea(QPoint(205, 5)));
        QVERIFY(context.isInTitleBarDraggableArea(QPoint(230, 30)));

        QWK::WidgetItemDelegate delegate;
        QCOMPARE(delegate.mapGeometryToScene(clipped), QRect(80, 0, 60, 30));
    }

    // Hidden, disabled and mouse-transparent widgets receive no mouse input, including through
    // an ancestor, and hit tests ignore them.
    void widgetIneligibleItemsAreIgnored() {
        constexpr auto transparent = Qt::WA_TransparentForMouseEvents;
        QWidget window;
        window.resize(400, 300);
        auto title = new QWidget(&window);
        title->setGeometry(0, 0, 400, 40);
        auto excluded = new QWidget(title);
        excluded->setGeometry(10, 0, 50, 40);
        auto container = new QWidget(title);
        container->setGeometry(100, 0, 100, 40);
        auto nested = new QWidget(container);
        nested->setGeometry(10, 0, 40, 40);
        auto button = new QWidget(title);
        button->setGeometry(300, 0, 50, 40);
        window.show();

        Context context;
        context.setup(&window, new QWK::WidgetItemDelegate());
        QVERIFY(context.setTitleBar(title));
        QVERIFY(context.setHitTestVisible(excluded, true));
        QVERIFY(context.setHitTestVisible(nested, true));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Close, button));
        const QPoint excludedPoint(20, 10), nestedPoint(120, 10), buttonPoint(320, 10);
        QWK::WindowAgentBase::SystemButton role = QWK::WindowAgentBase::Unknown;
        QVERIFY(!context.isInTitleBarDraggableArea(excludedPoint));
        QVERIFY(!context.isInTitleBarDraggableArea(nestedPoint));
        QVERIFY(context.isInSystemButtons(buttonPoint, &role));

        excluded->setEnabled(false);
        QVERIFY(context.isInTitleBarDraggableArea(excludedPoint));
        excluded->setEnabled(true);
        excluded->setAttribute(transparent);
        QCOMPARE(window.childAt(excludedPoint), title); // Qt input delivery as reference.
        QVERIFY(context.isInTitleBarDraggableArea(excludedPoint));
        excluded->setAttribute(transparent, false);
        excluded->hide();
        QVERIFY(context.isInTitleBarDraggableArea(excludedPoint));
        excluded->show();
        QVERIFY(!context.isInTitleBarDraggableArea(excludedPoint));

        // The attribute and the states of an ancestor apply to its descendants.
        container->setAttribute(transparent);
        QCOMPARE(window.childAt(nestedPoint), title);
        QVERIFY(context.isInTitleBarDraggableArea(nestedPoint));
        container->setAttribute(transparent, false);
        QCOMPARE(window.childAt(nestedPoint), nested);
        container->setEnabled(false);
        QVERIFY(context.isInTitleBarDraggableArea(nestedPoint));
        container->setEnabled(true);
        container->hide();
        QVERIFY(context.isInTitleBarDraggableArea(nestedPoint));
        container->show();
        QVERIFY(!context.isInTitleBarDraggableArea(nestedPoint));

        button->setAttribute(transparent);
        QVERIFY(!context.isInSystemButtons(buttonPoint, &role));
        QVERIFY(context.isInTitleBarDraggableArea(buttonPoint));
        button->setAttribute(transparent, false);
        button->setEnabled(false);
        QVERIFY(!context.isInSystemButtons(buttonPoint, &role));
        button->setEnabled(true);
        QVERIFY(context.isInSystemButtons(buttonPoint, &role));

        // A transparent title bar passes the whole title bar area through, buttons included.
        title->setAttribute(transparent);
        QCOMPARE(window.childAt(QPoint(250, 10)), nullptr);
        QVERIFY(!context.isInTitleBarDraggableArea(QPoint(250, 10)));
        QVERIFY(!context.isInSystemButtons(buttonPoint, &role));
    }

    // Only the part of a control inside the title bar takes part in hit tests. Opacity does not
    // affect hit tests, because a graphics effect changes only the painting of a widget.
    void widgetOutsideAndTransparentControls() {
        QWidget window;
        window.resize(400, 300);
        auto title = new QWidget(&window);
        title->setGeometry(0, 0, 400, 40);
        auto faded = new QWidget(title);
        faded->setGeometry(10, 0, 50, 40);
        auto fadedEffect = new QGraphicsOpacityEffect(faded);
        fadedEffect->setOpacity(0);
        faded->setGraphicsEffect(fadedEffect);
        auto fadedButton = new QWidget(title);
        fadedButton->setGeometry(200, 0, 50, 40);
        auto buttonEffect = new QGraphicsOpacityEffect(fadedButton);
        buttonEffect->setOpacity(0);
        fadedButton->setGraphicsEffect(buttonEffect);
        // Siblings of the title bar, therefore not clipped by it.
        auto overhang = new QWidget(&window);
        overhang->setGeometry(300, 20, 50, 40);
        auto below = new QWidget(&window);
        below->setGeometry(300, 100, 50, 40);
        window.show();

        QCOMPARE(window.childAt(20, 10), faded); // Qt input delivery as reference.
        QCOMPARE(window.childAt(320, 50), overhang);

        Context context;
        context.setup(&window, new QWK::WidgetItemDelegate());
        QVERIFY(context.setTitleBar(title));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Close, overhang));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Minimize, below));
        QVERIFY(context.setSystemButton(QWK::WindowAgentBase::Maximize, fadedButton));
        QVERIFY(context.setHitTestVisible(faded, true));

        QWK::WindowAgentBase::SystemButton role = QWK::WindowAgentBase::Unknown;
        QVERIFY(context.isInSystemButtons(QPoint(320, 30), &role));
        QCOMPARE(role, QWK::WindowAgentBase::Close);
        QVERIFY(!context.isInSystemButtons(QPoint(320, 50), &role));
        QVERIFY(!context.isInSystemButtons(QPoint(320, 110), &role));
        QVERIFY(context.isInSystemButtons(QPoint(210, 10), &role));
        QCOMPARE(role, QWK::WindowAgentBase::Maximize);
        QVERIFY(!context.isInTitleBarDraggableArea(QPoint(20, 10)));
        QVERIFY(context.isInTitleBarDraggableArea(QPoint(100, 10)));

        auto titleEffect = new QGraphicsOpacityEffect(title);
        titleEffect->setOpacity(0);
        title->setGraphicsEffect(titleEffect);
        QVERIFY(context.isInTitleBarDraggableArea(QPoint(100, 10)));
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
