/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/qscopeguard.h>
#include <QtTest/QTest>
#include "../shared/dispatchfilter.h"

#include <new>

#include "../shared/childprocess.h"

using namespace Qt::StringLiterals;

namespace {

    using Filter = QwkTest::DispatchFilter;

    using QwkTest::Dispatcher;

    struct Options {
        bool native;
        bool nested;
        bool consume;
    };
    void exerciseDestruction(Options options) {
        const auto [native, nested, consume] = options;
        /*
         * The address is reused immediately, which makes the continuation of a stale frame
         * observable without an allocator diagnostic. A stale frame must never enter the filters of
         * the replacement.
         */
        alignas(Dispatcher) unsigned char storage[sizeof(Dispatcher)];
        auto dispatcher = new (storage) Dispatcher(native);
        const auto cleanup = qScopeGuard([&] { dispatcher->~Dispatcher(); });
        Filter deleting, staleTail, replacementHead, replacementTail;
        QString calls;
        bool inNested = false;
        bool nestedConsumed = false;
        deleting.callback = [&] {
            calls += u'A';
            if (nested && !inNested) {
                inNested = true;
                nestedConsumed = dispatcher->dispatch();
                return consume;
            }
            dispatcher->~Dispatcher();
            dispatcher = new (storage) Dispatcher(native);
            dispatcher->install(&replacementHead);
            dispatcher->install(&replacementTail);
            return consume;
        };
        staleTail.callback = QwkTest::record(calls, u'S');
        replacementHead.callback = [&] {
            calls += u'B';
            dispatcher->remove(&replacementHead);
            return false;
        };
        replacementTail.callback = QwkTest::record(calls, u'C');
        dispatcher->install(&deleting);
        dispatcher->install(&staleTail);

        const bool consumed = dispatcher->dispatch();
        QCOMPARE(calls, nested ? u"AA"_s : u"A"_s);
        QVERIFY(consumed); // A destroyed dispatcher always stops delivery.
        if (nested)
            QVERIFY(nestedConsumed);
        QVERIFY(deleting.detached());
        QVERIFY(staleTail.detached());
        calls.clear();
        QVERIFY(!dispatcher->dispatch());
        QCOMPARE(calls, u"BC"_s);
    }
}

class DispatchLifetimeTest final : public QObject {
    Q_OBJECT
public:
    DispatchLifetimeTest() = default;
    ~DispatchLifetimeTest() override;

private Q_SLOTS:
    void destruction_data() {
        QTest::addColumn<bool>("native");
        QTest::addColumn<bool>("nested");
        QTest::addColumn<bool>("consume");
        for (bool native : {false, true}) {
            for (bool nested : {false, true}) {
                for (bool consume : {false, true}) {
                    const auto name =
                        u"%1-%2-%3"_s
                            .arg(native ? "native" : "shared", nested ? "nested" : "direct",
                                 consume ? "consume" : "pass")
                            .toUtf8();
                    QTest::newRow(name.constData()) << native << nested << consume;
                }
            }
        }
    }

    void destruction() {
        if (QwkTest::runInChildProcess())
            return;
        QFETCH(bool, native);
        QFETCH(bool, nested);
        QFETCH(bool, consume);
        exerciseDestruction({native, nested, consume});
    }

private:
    Q_DISABLE_COPY_MOVE(DispatchLifetimeTest)
};

DispatchLifetimeTest::~DispatchLifetimeTest() = default;

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const auto arguments = QwkTest::takeChildArgument(app.arguments());
    DispatchLifetimeTest test;
    return QTest::qExec(&test, arguments);
}

#include "tst_dispatchlifetime.moc"
