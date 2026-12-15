/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QAbstractEventDispatcher>
#include <QtCore/QAbstractNativeEventFilter>
#include <QtCore/qt_windows.h>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>
#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/win32windowprochook_p.h>
#include <QWKCore/private/windowchrome_p.h>
#include <QWKWidgets/widgetchrome.h>

#include <algorithm>
#include <functional>
#include <memory>

#include "../shared/childprocess.h"
#include "scenarios.h"

using namespace Qt::StringLiterals;

namespace {

    /** @brief Message that the test procedures record and answer without the original chain. */
    constexpr UINT probeMessage = WM_APP + 137;

    /**
     * @brief Order in which the procedures received the probe message: @c A and @c B for the
     *        procedures installed before the hook, @c L for the procedures installed after it.
     */
    QString calls;

    /** @brief State of one test procedure that subclasses the window around the hook. */
    struct Chain final {
        /** @brief Procedure that the test procedure replaced before the hook was installed. */
        WNDPROC original = nullptr;

        /** @brief Procedure that a procedure installed after the hook replaced. */
        WNDPROC after = nullptr;

        /** @brief Number of @c WM_NCDESTROY messages that the procedure received. */
        int destroyed = 0;

        /** @brief Action that runs during the probe message. */
        std::function<void()> action;
    } chainState[2];

    /**
     * @brief Procedure installed before the hook, which records and answers the probe message and
     *        passes every other message on.
     */
    template <int Index>
    LRESULT CALLBACK before(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
        auto &chain = chainState[Index];
        if (message == probeMessage) {
            calls += Index == 0 ? u'A' : u'B';
            const auto action = chain.action;
            if (action)
                action();
            return 100 + Index + LRESULT(wParam) + lParam;
        }
        if (message == WM_NCDESTROY)
            ++chain.destroyed;
        return ::CallWindowProcW(chain.original, hwnd, message, wParam, lParam);
    }

    /** @brief Procedure installed after the hook, which records the probe message. */
    template <int Index>
    LRESULT CALLBACK after(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == probeMessage)
            calls += u'L';
        return ::CallWindowProcW(chainState[Index].after, hwnd, message, wParam, lParam);
    }

    /** @brief Owner of the window chrome of a widget, which deletes the chrome with the owner. */
    class ChromeOwner final {
    public:
        ChromeOwner() = default;
        ~ChromeOwner();

        bool setup(QWidget *widget) {
            chrome = QWK::WidgetChrome::of(widget);
            return chrome;
        }

    private:
        QPointer<QWK::WidgetChrome> chrome;

        Q_DISABLE_COPY_MOVE(ChromeOwner)
    };

    ChromeOwner::~ChromeOwner() {
        delete chrome.data();
    }

    /** @brief Native event filter that runs an action during each @c WM_NCCALCSIZE. */
    class ReenterFilter final : public QAbstractNativeEventFilter {
    public:
        ReenterFilter() = default;
        ~ReenterFilter() override;

        std::function<void(MSG *)> action;
        bool nativeEventFilter(const QByteArray &, void *message, qintptr *) override {
            auto msg = static_cast<MSG *>(message);
            if (msg && msg->message == WM_NCCALCSIZE && action)
                action(msg);
            return false;
        }

    private:
        Q_DISABLE_COPY_MOVE(ReenterFilter)
    };

    ReenterFilter::~ReenterFilter() = default;

    /** @brief Rectangle and result of one @c WM_NCCALCSIZE sent by the test. */
    struct Calculation final {
        RECT rect = {200, 200, 840, 600};
        LRESULT result = 0;
        [[nodiscard]] QRect geometry() const {
            return QRect(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
        }
    };

    /** @brief Sends @c WM_NCCALCSIZE for a fixed window rectangle and returns the calculation. */
    Calculation calculate(HWND hwnd) {
        Calculation value;
        value.result =
            ::SendMessageW(hwnd, WM_NCCALCSIZE, FALSE, reinterpret_cast<LPARAM>(&value.rect));
        return value;
    }

    /** @brief Returns the current window procedure of a window. */
    WNDPROC procedure(HWND hwnd) {
        return reinterpret_cast<WNDPROC>(::GetWindowLongPtrW(hwnd, GWLP_WNDPROC));
    }

    /*
     * QCOMPARE passes pointers as const volatile void *, and GCC rejects that implicit
     * conversion for function pointers.
     */
    const void *address(WNDPROC proc) {
        return reinterpret_cast<const void *>(proc);
    }

    /** @brief Replaces the window procedure of a window and returns the previous procedure. */
    WNDPROC replace(HWND hwnd, WNDPROC proc) {
        return reinterpret_cast<WNDPROC>(
            ::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(proc)));
    }
}

class WindowProcTest final : public QObject {
    Q_OBJECT
public:
    WindowProcTest() = default;
    ~WindowProcTest() override;

private Q_SLOTS:
    void registrationFailures_data() {
        QwkTest::addScenarios({"invalid-window", "conflicting-owner"});
    }

    void registrationFailures() {
        if (QwkTest::runInChildProcess())
            return;
        QFETCH(QString, scenario);
        using QWK::Win32WindowProcHook;
        QWidget first, second;
        const auto hwnd = reinterpret_cast<HWND>(first.winId());
        const auto original = ::GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
        const auto owner = QWK::WidgetChrome::of(&first);
        const auto other = QWK::WidgetChrome::of(&second);
        QVERIFY(owner && other);
        const auto backend = [](QWK::WindowChrome *chrome) {
            return qobject_cast<QWK::Win32Backend *>(
                QWK::WindowChromePrivate::get(chrome)->backend());
        };
        const auto active = backend(owner);
        const auto candidate = backend(other);
        QVERIFY(active && candidate && active != candidate);
        const auto installed = ::GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
        QVERIFY(installed && installed != original);
        if (scenario == u"invalid-window") {
            const auto invalid = reinterpret_cast<HWND>(quintptr(0xdead0000));
            QVERIFY(!::IsWindow(invalid));
            for (int attempt = 0; attempt < 2; ++attempt) {
                QTest::ignoreMessage(QtWarningMsg,
                                     QRegularExpression(u"failed to subclass window"_s));
                QVERIFY(!Win32WindowProcHook::install(invalid, candidate));
                Win32WindowProcHook::uninstall(invalid, candidate);
            }
        } else {
            QTest::ignoreMessage(QtWarningMsg,
                                 "QWindowKit: window already managed or being destroyed");
            QVERIFY(!Win32WindowProcHook::install(hwnd, candidate));
            Win32WindowProcHook::uninstall(hwnd, candidate);
        }
        QCOMPARE(::GetWindowLongPtrW(hwnd, GWLP_WNDPROC), installed);
        QVERIFY(Win32WindowProcHook::install(hwnd, active));
        owner->setEnabled(false);
        QCOMPARE(::GetWindowLongPtrW(hwnd, GWLP_WNDPROC), original);
        owner->resetEnabled();
        QCOMPARE(::GetWindowLongPtrW(hwnd, GWLP_WNDPROC), installed);
        // A stale unregister must leave the replacement registration intact.
        Win32WindowProcHook::uninstall(hwnd, candidate);
        QCOMPARE(::GetWindowLongPtrW(hwnd, GWLP_WNDPROC), installed);
    }

    void chains_data() {
        QwkTest::addScenarios(
            {"distinct", "detach", "later-subclass", "destroy-detached", "detach-in-callback"});
    }

    void chains() {
        if (QwkTest::runInChildProcess())
            return;
        QFETCH(QString, scenario);
        QCOMPARE(QGuiApplication::platformName(), u"windows"_s);
        auto first = std::make_unique<QWidget>();
        auto second = std::make_unique<QWidget>();
        const auto hwndA = reinterpret_cast<HWND>(first->winId());
        const auto hwndB = reinterpret_cast<HWND>(second->winId());
        chainState[0].original = replace(hwndA, before<0>);
        chainState[1].original = replace(hwndB, before<1>);
        QVERIFY(chainState[0].original && chainState[1].original);
        std::unique_ptr<ChromeOwner> chromeA, chromeB;
        const auto attachBoth = [&] {
            chromeA = std::make_unique<ChromeOwner>();
            chromeB = std::make_unique<ChromeOwner>();
            return chromeA->setup(first.get()) && chromeB->setup(second.get());
        };
        QVERIFY(attachBoth());
        QCOMPARE(QWK::BackendRegistry::select().displayName(), u"win32"_s);
        QCOMPARE(reinterpret_cast<HWND>(first->winId()), hwndA);
        QCOMPARE(reinterpret_cast<HWND>(second->winId()), hwndB);

        if (scenario == u"detach") {
            chromeA.reset();
            chromeB.reset();
            QCOMPARE(address(procedure(hwndA)), address(before<0>));
            QCOMPARE(address(procedure(hwndB)), address(before<1>));
        } else if (scenario == u"later-subclass" || scenario == u"destroy-detached") {
            chainState[0].after = replace(hwndA, after<0>);
            chainState[1].after = replace(hwndB, after<1>);
            QVERIFY(chainState[0].after && chainState[1].after);
            chromeA.reset();
            chromeB.reset();
            const auto checkSubclasses = [&] {
                QCOMPARE(address(procedure(hwndA)), address(after<0>));
                QCOMPARE(address(procedure(hwndB)), address(after<1>));
            };
            checkSubclasses();
            if (scenario == u"later-subclass") {
                // The retained hook below the later subclass is reused without a cycle.
                QVERIFY(attachBoth());
                checkSubclasses();
            }
        } else if (scenario == u"detach-in-callback") {
            chainState[0].action = [&] { chromeA.reset(); };
            chainState[1].action = [&] { chromeB.reset(); };
        }

        calls.clear();
        QCOMPARE(::SendMessageW(hwndA, probeMessage, 7, 11), LRESULT(118));
        QCOMPARE(::SendMessageW(hwndB, probeMessage, 13, 17), LRESULT(131));
        const bool later = scenario == u"later-subclass" || scenario == u"destroy-detached";
        QCOMPARE(calls, later ? u"LALB"_s : u"AB"_s);

        // Teardown must reach both independent predecessors, including inactive hooks.
        first.reset();
        second.reset();
        QVERIFY(!::IsWindow(hwndA));
        QVERIFY(!::IsWindow(hwndB));
        QCOMPARE(chainState[0].destroyed, 1);
        QCOMPARE(chainState[1].destroyed, 1);
        chromeA.reset();
        chromeB.reset();

        // A fresh native registration after teardown must never forward to either old chain.
        QWidget fresh;
        const auto freshHwnd = reinterpret_cast<HWND>(fresh.winId());
        const auto freshProc = procedure(freshHwnd);
        ChromeOwner freshChrome;
        QVERIFY(freshChrome.setup(&fresh));
        calls.clear();
        QCOMPARE(::SendMessageW(freshHwnd, probeMessage, 0, 0),
                 ::CallWindowProcW(freshProc, freshHwnd, probeMessage, 0, 0));
        QVERIFY(calls.isEmpty());
    }

    void reentrancy_data() {
        QwkTest::addScenarios({"same-window", "other-window", "unmanaged-window", "inactive-window",
                               "two-level", "delete-outer-chrome", "replace-outer-chrome",
                               "unrelated-message"});
    }

    void reentrancy() {
        if (QwkTest::runInChildProcess())
            return;
        QFETCH(QString, scenario);
        QCOMPARE(QGuiApplication::platformName(), u"windows"_s);
        QWidget first, second, plain;
        const auto hwndA = reinterpret_cast<HWND>(first.winId());
        const auto hwndB = reinterpret_cast<HWND>(second.winId());
        const auto hwndPlain = reinterpret_cast<HWND>(plain.winId());
        auto chromeA = std::make_unique<ChromeOwner>();
        ChromeOwner chromeB;
        QVERIFY(chromeA->setup(&first));
        QVERIFY(chromeB.setup(&second));
        QCOMPARE(QWK::BackendRegistry::select().displayName(), u"win32"_s);
        if (scenario == u"inactive-window") {
            ChromeOwner temporary;
            QVERIFY(temporary.setup(&plain));
            chainState[0].after = replace(hwndPlain, after<0>);
            QVERIFY(chainState[0].after);
        }
        const auto baselineA = calculate(hwndA);
        const auto baselineB = calculate(hwndB);
        const auto baselinePlain = calculate(hwndPlain);
        int depth = 0;
        int visits = 0;
        int deepest = 0;
        bool enabled = true;
        bool replacementSetup = false;
        bool foreignConsumed = false;
        Calculation inner, innermost, foreign;
        qintptr foreignResult = 12345;
        ReenterFilter filter;
        filter.action = [&](MSG *msg) {
            if (!enabled)
                return;
            ++visits;
            ++depth;
            deepest = std::max<int>(deepest, depth);
            if (depth == 1) {
                if (scenario == u"unrelated-message") {
                    /*
                     * Explicit dispatcher probe with the same HWND and type and a different message
                     * payload.
                     */
                    MSG different = *msg;
                    different.lParam = reinterpret_cast<LPARAM>(&foreign.rect);
                    enabled = false;
                    foreignConsumed = QAbstractEventDispatcher::instance()->filterNativeEvent(
                        "windows_generic_MSG", &different, &foreignResult);
                    enabled = true;
                } else {
                    const auto target =
                        scenario == u"same-window" ? hwndA
                        : (scenario == u"unmanaged-window" || scenario == u"inactive-window")
                            ? hwndPlain
                            : hwndB;
                    inner = calculate(target);
                }
            } else if (depth == 2) {
                if (scenario == u"two-level") {
                    innermost = calculate(hwndA);
                } else if (scenario == u"delete-outer-chrome" ||
                           scenario == u"replace-outer-chrome") {
                    enabled = false;
                    chromeA.reset();
                    if (scenario == u"replace-outer-chrome") {
                        chromeA = std::make_unique<ChromeOwner>();
                        replacementSetup = chromeA->setup(&first);
                    }
                    enabled = true;
                }
            }
            --depth;
        };
        QCoreApplication::instance()->installNativeEventFilter(&filter);
        const auto outer = calculate(hwndA);
        enabled = false;
        QCOMPARE(depth, 0);
        if (scenario == u"unrelated-message") {
            QCOMPARE(visits, 1);
            QVERIFY(!foreignConsumed);
            QCOMPARE(foreign.geometry(), Calculation{}.geometry());
            QCOMPARE(foreignResult, qintptr(12345));
        } else {
            QCOMPARE(visits, scenario == u"two-level" ? 3 : 2);
            QCOMPARE(deepest, scenario == u"two-level" ? 3 : 2);
            const auto expected =
                scenario == u"same-window" ? baselineA
                : (scenario == u"unmanaged-window" || scenario == u"inactive-window")
                    ? baselinePlain
                    : baselineB;
            QCOMPARE(inner.geometry(), expected.geometry());
            QCOMPARE(inner.result, expected.result);
        }
        if (scenario == u"two-level") {
            QCOMPARE(innermost.geometry(), baselineA.geometry());
            QCOMPARE(innermost.result, baselineA.result);
        }
        if (scenario == u"delete-outer-chrome" || scenario == u"replace-outer-chrome") {
            if (scenario == u"replace-outer-chrome")
                QVERIFY(replacementSetup);
            else
                QVERIFY(!chromeA);
            chromeA.reset();
            // The old frame must not use either a deleted or a replacement backend.
            const auto detached = calculate(hwndA);
            QCOMPARE(outer.geometry(), detached.geometry());
            QCOMPARE(outer.result, detached.result);
            QVERIFY(outer.geometry() != baselineA.geometry());
        } else {
            QCOMPARE(outer.geometry(), baselineA.geometry());
            QCOMPARE(outer.result, baselineA.result);
        }
        QCoreApplication::instance()->removeNativeEventFilter(&filter);
        // No stale frame may remain after the outermost dispatch.
        QCOMPARE(calculate(hwndPlain).geometry(), baselinePlain.geometry());
    }

private:
    Q_DISABLE_COPY_MOVE(WindowProcTest)
};

WindowProcTest::~WindowProcTest() = default;

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    return QwkTest::runWindowTest<WindowProcTest>(app);
}

#include "tst_win32windowproc.moc"
