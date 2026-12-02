// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#include <functional>
#include <memory>

#include <QtCore/QPointer>
#include <QtGui/QGuiApplication>
#include <QtGui/QPlatformSurfaceEvent>
#include <QtTest/QTest>
#include "windowcontextfixture.h"

namespace {
    // Uses the default WindowItemDelegate factory, therefore the production
    // WindowWinIdChangeEventFilter tracks the native handle of the QWindow host.
    class Delegate : public QwkTest::Delegate {
    public:
        using QwkTest::Delegate::Delegate;
        QWK::WinIdChangeEventFilter *
            createWinIdEventFilter(QObject *host,
                                   QWK::AbstractWindowContext *context) const override {
            return WindowItemDelegate::createWinIdEventFilter(host, context);
        }
    };

    class Context : public QWK::AbstractWindowContext {
    public:
        QList<QPair<WId, WId>> handles;
        QList<bool> handleAttached; // Whether the QWindow still had a platform window.

    protected:
        void winIdChanged(WId id, WId oldId) override {
            handles.append(qMakePair(id, oldId));
            handleAttached.append(m_windowHandle && m_windowHandle->handle());
        }
    };

    // Runs an action for each WinIdChange that the context dispatches to shared filters.
    class Observer : public QWK::SharedEventFilter {
    public:
        std::function<void()> action;
        int notifications = 0;

    protected:
        bool sharedEventFilter(QObject *, QEvent *event) override {
            if (event->type() == QEvent::WinIdChange) {
                ++notifications;
                const auto callback = action;
                if (callback)
                    callback();
            }
            return false;
        }
    };
}

class WinIdFilterTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void followsPlatformSurfaceLifetime() {
        QWindow window;
        Context context;
        context.setup(&window, new Delegate(&window));
        QCOMPARE(context.windowId(), WId(0));
        QVERIFY(context.handles.isEmpty());

        window.create();
        const WId first = window.winId();
        QVERIFY(first != 0);
        QCOMPARE(context.windowId(), first);
        QCOMPARE(context.handles, (QList<QPair<WId, WId>>{
                                      {first, 0}
        }));

        window.destroy();
        // The handle is reported as gone before the platform window is destroyed, therefore
        // platform code can still release resources that belong to the old handle.
        QCOMPARE(context.windowId(), WId(0));
        QCOMPARE(context.handles.last(), qMakePair(WId(0), first));
        QCOMPARE(context.handleAttached, (QList<bool>{true, true}));

        window.create();
        const WId second = window.winId();
        QVERIFY(second != 0);
        QCOMPARE(context.windowId(), second);
        QCOMPARE(context.handles.last(), qMakePair(second, WId(0)));
        QCOMPARE(context.handles.size(), 3);
    }

    void setupAfterCreationReadsExistingHandle() {
        QWindow window;
        window.create();
        Context context;
        context.setup(&window, new Delegate(&window));
        QCOMPARE(context.windowId(), window.winId());
        QCOMPARE(context.handles, (QList<QPair<WId, WId>>{
                                      {window.winId(), 0}
        }));
    }

    void contextDestroyedBeforeWindow() {
        QWindow window;
        {
            Context context;
            context.setup(&window, new Delegate(&window));
            window.create();
            QCOMPARE(context.handles.size(), 1);
        }
        // The filter belonged to the destroyed context and must no longer be installed.
        window.destroy();
        window.create();
        QVERIFY(window.winId() != 0);
    }

    // Qt continues the delivery to the receiver unless the filter consumes the event, therefore
    // the filter consumes it if a callback deleted the receiver.
    void receiverDeletedDuringSurfaceNotification() {
        auto window = std::make_unique<QWindow>();
        Context context;
        context.setup(window.get(), new Delegate(window.get()));
        window->create();
        const WId id = window->winId();
        Observer observer;
        observer.action = [&] { window.reset(); };
        context.installSharedEventFilter(&observer);
        QPlatformSurfaceEvent event(QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed);
        QVERIFY(QCoreApplication::sendEvent(window.get(), &event));
        QVERIFY(!window);
        QCOMPARE(observer.notifications, 1);
        QCOMPARE(context.handles.last(), qMakePair(WId(0), id));
        context.removeSharedEventFilter(&observer);
    }

    // The filter belongs to the context and is destroyed together with it.
    void contextDeletedDuringSurfaceNotification() {
        QWindow window;
        auto context = std::make_unique<Context>();
        context->setup(&window, new Delegate(&window));
        window.create();
        Observer observer;
        observer.action = [&] { context.reset(); };
        context->installSharedEventFilter(&observer);
        window.destroy();
        QVERIFY(!context);
        QCOMPARE(observer.notifications, 1);
        window.create();
        QVERIFY(window.winId() != 0);
    }

    // A nested destruction notification restores the state of the outer notification.
    void nestedSurfaceNotification() {
        QWindow window;
        Context context;
        context.setup(&window, new Delegate(&window));
        window.create();
        Observer observer;
        QList<WId> ids;
        observer.action = [&] {
            ids.append(context.windowId());
            if (observer.notifications != 1)
                return;
            QPlatformSurfaceEvent nested(QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed);
            QCoreApplication::sendEvent(&window, &nested);
            // The native window still exists, but the outer notification has not finished.
            context.notifyWinIdChange();
            ids.append(context.windowId());
        };
        context.installSharedEventFilter(&observer);
        window.destroy();
        QCOMPARE(observer.notifications, 1);
        QCOMPARE(ids, QList<WId>({0, 0}));
        observer.action = {};
        window.create();
        QCOMPARE(observer.notifications, 2);
        QCOMPARE(context.windowId(), window.winId());
        QVERIFY(context.windowId() != 0);
        context.removeSharedEventFilter(&observer);
    }

    void defaultDelegateHooks() {
        QWindow window;
        Delegate delegate(&window);
        delegate.resetQtGrabbedControl(&window); // No grabbed control exists for a QWindow host.
        QCOMPARE(delegate.operations, QStringList());
    }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    WinIdFilterTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_winidfilter.moc"
