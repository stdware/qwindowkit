/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QAbstractEventDispatcher>
#include <QtTest/QTest>
#include "../shared/dispatchfilter.h"

#include <functional>
#include <memory>
#include <optional>

using namespace Qt::StringLiterals;

namespace {
    /*
     * The adapters only select the production dispatcher. All expected call sequences below are
     * literal values, independent of the list and depth implementation of the dispatcher.
     */
    using Filter = QwkTest::DispatchFilter;

    using QwkTest::Dispatcher;
    using QwkTest::record;

    void dispatcherRows() {
        QTest::addColumn<bool>("native");
        QTest::newRow("shared") << false;
        QTest::newRow("native") << true;
    }

    class AppFilter final : public QWK::AppNativeEventFilter {
    public:
        AppFilter() = default;
        ~AppFilter() override;

        std::function<bool()> callback;
        bool nativeEventFilter(const QByteArray &type, void *, qintptr *) override {
            if (type != "qwk-unit-test")
                return false;
            auto action = callback;
            return action();
        }

    private:
        Q_DISABLE_COPY_MOVE(AppFilter)
    };

    AppFilter::~AppFilter() = default;

    bool dispatchAppEvent() {
        qintptr result = 0;
        int message = 0;
        return QAbstractEventDispatcher::instance()->filterNativeEvent("qwk-unit-test", &message,
                                                                       &result);
    }
}

class EventDispatchTest final : public QObject {
    Q_OBJECT
public:
    EventDispatchTest() = default;
    ~EventDispatchTest() override;

private Q_SLOTS:
    void argumentsAndEmpty_data() {
        dispatcherRows();
    }
    void argumentsAndEmpty() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        QVERIFY(!dispatcher.dispatch());
        dispatcher.install(nullptr);
        Filter filter;
        dispatcher.install(&filter);
        filter.callback = [&] {
            if (native)
                *filter.resultSeen = 73;
            return true;
        };
        QVERIFY(dispatcher.dispatch());
        if (native) {
            QCOMPARE(filter.typeSeen, "unit-test"_ba);
            QCOMPARE(filter.messageSeen, static_cast<void *>(&dispatcher.message));
            QCOMPARE(filter.resultSeen, &dispatcher.result);
            QCOMPARE(dispatcher.result, qintptr(73));
        } else {
            QCOMPARE(filter.objectSeen, &dispatcher.object);
            QCOMPARE(filter.eventSeen, &dispatcher.event);
        }
    }

    void orderAndConsumption_data() {
        dispatcherRows();
    }
    void orderAndConsumption() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        Filter a, b, c;
        QString calls;
        bool consume = true;
        a.callback = record(calls, u'A');
        b.callback = [&] {
            calls += u'B';
            return consume;
        };
        c.callback = record(calls, u'C');
        for (auto *filter : {&a, &b, &c})
            dispatcher.install(filter);
        QVERIFY(dispatcher.dispatch());
        QCOMPARE(calls, u"AB"_s);
        calls.clear();
        consume = false;
        QVERIFY(!dispatcher.dispatch());
        QCOMPARE(calls, u"ABC"_s);
    }

    void replacementAtSameAddress_data() {
        dispatcherRows();
    }
    void replacementAtSameAddress() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        QString calls;
        std::optional<Filter> slot = std::nullopt;
        slot.emplace().callback = record(calls, u'A');
        Filter replacement;
        replacement.callback = [&] {
            calls += u'B';
            slot.emplace().callback = record(calls, u'C');
            dispatcher.install(&*slot);
            return false;
        };
        dispatcher.install(&*slot);
        dispatcher.install(&replacement);
        QVERIFY(!dispatcher.dispatch());
        QCOMPARE(calls, u"ABC"_s);
    }

    void registrationAndTransfer_data() {
        dispatcherRows();
    }
    void registrationAndTransfer() {
        QFETCH(bool, native);
        Dispatcher first(native), second(native);
        Filter filter;
        int calls = 0;
        filter.callback = [&] {
            ++calls;
            return false;
        };
        first.install(&filter);
        first.install(&filter);
        second.install(&filter); // One dispatcher owns the registration at a time.
        second.remove(&filter);  // Removing a foreign filter must leave it attached.
        QVERIFY(!filter.detached());
        first.dispatch();
        second.dispatch();
        QCOMPARE(calls, 1);
        first.remove(&filter);
        first.remove(&filter);
        QVERIFY(filter.detached());
        second.install(&filter);
        first.dispatch();
        second.dispatch();
        QCOMPARE(calls, 2);
    }

    void removeSelf_data() {
        dispatcherRows();
    }
    void removeSelf() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        Filter a, b;
        QString calls;
        a.callback = [&] {
            calls += u'A';
            dispatcher.remove(&a);
            // A null filter must not match the tombstone of a removed registration.
            dispatcher.remove(nullptr);
            return false;
        };
        b.callback = record(calls, u'B');
        dispatcher.install(&a);
        dispatcher.install(&b);
        QVERIFY(!dispatcher.dispatch());
        QCOMPARE(calls, u"AB"_s);
        QVERIFY(a.detached());
        calls.clear();
        dispatcher.dispatch();
        QCOMPARE(calls, u"B"_s);
    }

    void destroyNext_data() {
        dispatcherRows();
    }
    void destroyNext() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        Filter a, c;
        auto b = std::make_unique<Filter>();
        QString calls;
        a.callback = [&] {
            calls += u'A';
            b.reset();
            return false;
        };
        b->callback = record(calls, u'B');
        c.callback = record(calls, u'C');
        dispatcher.install(&a);
        dispatcher.install(b.get());
        dispatcher.install(&c);
        dispatcher.dispatch();
        QCOMPARE(calls, u"AC"_s);
        calls.clear();
        dispatcher.dispatch();
        QCOMPARE(calls, u"AC"_s);
    }

    void destroySelfAndConsume_data() {
        dispatcherRows();
    }
    void destroySelfAndConsume() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        auto a = std::make_unique<Filter>();
        Filter b;
        QString calls;
        a->callback = [&] {
            calls += u'A';
            a.reset();
            return true;
        };
        b.callback = record(calls, u'B');
        dispatcher.install(a.get());
        dispatcher.install(&b);
        QVERIFY(dispatcher.dispatch());
        QCOMPARE(calls, u"A"_s);
        calls.clear();
        QVERIFY(!dispatcher.dispatch());
        QCOMPARE(calls, u"B"_s);
    }

    void appendDuringDispatch_data() {
        dispatcherRows();
    }
    void appendDuringDispatch() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        Filter a, b, c;
        QString calls;
        a.callback = [&] {
            calls += u'A';
            dispatcher.install(&c);
            return false;
        };
        b.callback = record(calls, u'B');
        c.callback = record(calls, u'C');
        dispatcher.install(&a);
        dispatcher.install(&b);
        dispatcher.dispatch();
        QCOMPARE(calls, u"ABC"_s);
        calls.clear();
        dispatcher.dispatch();
        QCOMPARE(calls, u"ABC"_s);
    }

    void reinstallDuringDispatch_data() {
        dispatcherRows();
    }
    void reinstallDuringDispatch() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        Filter a, b;
        QString calls;
        int reinstalls = 0;
        // The bound keeps a defective dispatcher from looping until the process deadline.
        a.callback = [&] {
            calls += u'A';
            if (reinstalls++ < 8) {
                dispatcher.remove(&a);
                dispatcher.install(&a);
            }
            return false;
        };
        b.callback = record(calls, u'B');
        dispatcher.install(&a);
        dispatcher.install(&b);
        QVERIFY(!dispatcher.dispatch());
        QCOMPARE(calls, u"AB"_s);
        QVERIFY(!a.detached());
        calls.clear();
        QVERIFY(!dispatcher.dispatch());
        QCOMPARE(calls, u"BA"_s);
    }

    void nestedRemoval_data() {
        dispatcherRows();
    }
    void nestedRemoval() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        Filter a, b, c;
        QString calls;
        bool nested = false;
        bool innerConsumed = false;
        a.callback = [&] {
            calls += nested ? u'a' : u'A';
            if (!nested) {
                nested = true;
                innerConsumed = dispatcher.dispatch();
                nested = false;
            }
            return false;
        };
        b.callback = [&] {
            calls += u'b';
            dispatcher.remove(&a);
            dispatcher.remove(&b);
            return true;
        };
        c.callback = record(calls, u'C');
        for (auto *filter : {&a, &b, &c})
            dispatcher.install(filter);
        QVERIFY(!dispatcher.dispatch());
        QVERIFY(innerConsumed);
        QCOMPARE(calls, u"AabC"_s);
        QVERIFY(a.detached());
        QVERIFY(b.detached());
        calls.clear();
        dispatcher.dispatch();
        QCOMPARE(calls, u"C"_s);
    }

    void dispatcherDestroyedFirst_data() {
        dispatcherRows();
    }
    void dispatcherDestroyedFirst() {
        QFETCH(bool, native);
        Filter filter;
        int calls = 0;
        filter.callback = [&] {
            ++calls;
            return false;
        };
        {
            Dispatcher dispatcher(native);
            dispatcher.install(&filter);
            QVERIFY(!filter.detached());
        }
        QVERIFY(filter.detached());
        Dispatcher replacement(native);
        replacement.install(&filter);
        replacement.dispatch();
        QCOMPARE(calls, 1);
    }

    void filterDestroyedFirst_data() {
        dispatcherRows();
    }
    void filterDestroyedFirst() {
        QFETCH(bool, native);
        Dispatcher dispatcher(native);
        int calls = 0;
        {
            Filter filter;
            filter.callback = [&] {
                ++calls;
                return true;
            };
            dispatcher.install(&filter);
            QVERIFY(dispatcher.dispatch());
        }
        QVERIFY(!dispatcher.dispatch());
        QCOMPARE(calls, 1);
    }

    void independentRegistrations() {
        QWK::SharedEventDispatcher shared;
        QWK::NativeEventDispatcher native;
        Filter filter;
        QObject object;
        QEvent event(QEvent::User);
        int message = 0;
        qintptr result = 0;
        int calls = 0;
        filter.callback = [&] {
            ++calls;
            return false;
        };
        const auto checkBoth = [&] {
            QVERIFY(!shared.sharedDispatch(&object, &event));
            QVERIFY(!native.nativeDispatch("independent", &message, &result));
        };
        shared.installSharedEventFilter(&filter);
        native.installNativeEventFilter(&filter);
        checkBoth();
        QCOMPARE(calls, 2);

        shared.removeSharedEventFilter(&filter);
        QVERIFY(!filter.detached());
        checkBoth();
        QCOMPARE(calls, 3);
        shared.installSharedEventFilter(&filter);
        native.removeNativeEventFilter(&filter);
        QVERIFY(!filter.detached());
        checkBoth();
        QCOMPARE(calls, 4);
        shared.removeSharedEventFilter(&filter);
        QVERIFY(filter.detached());
    }

    void appFilterUnregisters() {
        int calls = 0;
        {
            AppFilter filter;
            filter.callback = [&] {
                ++calls;
                return true;
            };
            QVERIFY(dispatchAppEvent());
            QCOMPARE(calls, 1);
        }
        QVERIFY(!dispatchAppEvent());
        QCOMPARE(calls, 1);
    }

    void lastAppFilterDestroyedInCallback_data() {
        QTest::addColumn<bool>("nested");
        QTest::addColumn<bool>("consume");
        QTest::newRow("direct-pass") << false << false;
        QTest::newRow("direct-consume") << false << true;
        QTest::newRow("nested-pass") << true << false;
        QTest::newRow("nested-consume") << true << true;
    }

    void lastAppFilterDestroyedInCallback() {
        QFETCH(bool, nested);
        QFETCH(bool, consume);
        auto filter = std::make_unique<AppFilter>();
        int calls = 0;
        bool innerConsumed = false;
        filter->callback = [&] {
            ++calls;
            if (nested && calls == 1)
                innerConsumed = dispatchAppEvent();
            else
                filter.reset();
            return consume;
        };
        QCOMPARE(dispatchAppEvent(), consume);
        if (nested)
            QCOMPARE(innerConsumed, consume);
        QVERIFY(!filter);
        QVERIFY(!dispatchAppEvent());
        QCOMPARE(calls, nested ? 2 : 1);
        {
            AppFilter replacement;
            replacement.callback = [&] {
                ++calls;
                return true;
            };
            QVERIFY(dispatchAppEvent());
            QCOMPARE(calls, nested ? 3 : 2);
        }
        QVERIFY(!dispatchAppEvent());
    }

private:
    Q_DISABLE_COPY_MOVE(EventDispatchTest)
};

EventDispatchTest::~EventDispatchTest() = default;

QTEST_GUILESS_MAIN(EventDispatchTest)
#include "tst_eventdispatch.moc"
