/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QPointer>
#include <QtCore/QScopeGuard>
#include <QtCore/QStringList>
#include <QtGui/QCloseEvent>
#include <QtGui/QScreen>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QWidget>

#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/win32backend_p.h>
#include <QWKWidgets/widgetchrome.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <new>
#include <utility>

#include "../shared/childprocess.h"
#include "scenarios.h"

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using QWK::WindowChrome;

namespace {

    /** @brief Pages of destroyed backends, which remain reserved and inaccessible. */
    QList<void *> retiredPages;

    /**
     * @brief Allocates the storage of a backend on pages of its own.
     *
     * The address remains reserved after the destruction. Every stale read or write faults in the
     * isolated child process, independently of heap reuse and of sanitizers.
     */
    void *allocatePage(size_t size) {
        auto page = ::VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!page)
            throw std::bad_alloc();
        return page;
    }
    /** @brief Makes the pages of a destroyed backend inaccessible instead of releasing them. */
    void retirePage(void *page, size_t size) {
        DWORD old = 0;
        if (!::VirtualProtect(page, size, PAGE_NOACCESS, &old))
            qFatal("Cannot protect retired test allocation");
        retiredPages.append(page);
    }

    class Backend;

    /** @brief Backend created last, which a test reads while it exists. */
    Backend *lastBackend = nullptr;

    /** @brief Windows backend whose storage faults after its destruction. */
    class Backend final : public QWK::Win32Backend {
        Q_OBJECT
    public:
        explicit Backend(QWK::BackendContext context) : Win32Backend(context) {
            lastBackend = this;
        }

        ~Backend() override;

        static void *operator new(size_t size) {
            return allocatePage(size);
        }
        static void operator delete(void *page) {
            retirePage(page, sizeof(Backend));
        }
        void prepareLeave(QWK::WindowPart part) {
            m_input.setLeaveState(part, part == QWK::WindowPart::ChromeButton);
        }

        /** @brief Returns whether no click on the window icon is pending. */
        [[nodiscard]] bool iconStateClear() const {
            return m_menu.idle();
        }

    private:
        Q_DISABLE_COPY_MOVE(Backend)
    };

    Backend::~Backend() {
        if (lastBackend == this)
            lastBackend = nullptr;
    }

    /** @brief Descriptor for the backend with protected storage. */
    const QWK::BackendDescriptor backendDescriptor = {
        "win32",
        [](const QString &) { return true; },
        QWK::BackendDescriptor::construct<Backend>,
        [](WindowChrome::Effect) { return true; },
        [](WindowChrome::Feature) { return true; },
    };

    // The trace must survive the deletion of the window during the menu loop.
    struct MenuTrace {
        QStringList events;

        void record(HWND owner, QStringView event) {
            events.append(u"%1 ms %2 owner=%3 foreground=%4 capture=%5"_s.arg(::GetTickCount64())
                              .arg(event)
                              .arg(quintptr(owner), 0, 16)
                              .arg(quintptr(::GetForegroundWindow()), 0, 16)
                              .arg(quintptr(::GetCapture()), 0, 16));
        }
    };

    /**
     * @brief Runs an action once inside the system menu loop and counts close requests.
     */
    class MenuWindow final : public QWidget {
        Q_OBJECT
    public:
        explicit MenuWindow(MenuTrace &trace) : m_trace(trace) {
        }
        ~MenuWindow() override;

        std::function<void(HWND)> menuAction;
        enum class Trigger : quint8 { Dispatch, Idle, Cancel, Navigate };
        Trigger trigger = Trigger::Dispatch;
        bool canceled = false;
        int closeRequests = 0;
        void recreate() {
            destroy();
            create();
        }

    protected:
        bool nativeEvent([[maybe_unused]] const QByteArray &type, void *message,
                         qintptr *result) override {
            const auto msg = static_cast<MSG *>(message);
            constexpr UINT dispatch = WM_APP + 1;
            switch (msg->message) {
                case WM_ENTERMENULOOP:
                    m_trace.record(msg->hwnd, u"WM_ENTERMENULOOP");
                    break;
                case WM_INITMENUPOPUP:
                    m_trace.record(msg->hwnd, u"WM_INITMENUPOPUP");
                    if (menuAction) {
                        if (trigger == Trigger::Dispatch)
                            ::PostMessageW(msg->hwnd, dispatch, 0, 0);
                        else if (trigger == Trigger::Cancel)
                            ::PostMessageW(msg->hwnd, WM_CANCELMODE, 0, 0);
                        else if (trigger == Trigger::Navigate)
                            ::PostMessageW(msg->hwnd, WM_KEYDOWN, VK_UP, 1);
                    }
                    break;
                case WM_CANCELMODE:
                    m_trace.record(msg->hwnd, u"WM_CANCELMODE");
                    canceled = true;
                    break;
                case WM_CAPTURECHANGED:
                    m_trace.record(msg->hwnd, u"WM_CAPTURECHANGED");
                    break;
                case WM_EXITMENULOOP:
                    m_trace.record(msg->hwnd, u"WM_EXITMENULOOP");
                    menuAction = {};
                    break;
            }
            const bool idle = msg->message == WM_ENTERIDLE && msg->wParam == MSGF_MENU;
            if (idle)
                m_trace.record(msg->hwnd, u"WM_ENTERIDLE");
            const bool run = trigger == Trigger::Dispatch ? msg->message == dispatch : idle;
            if (run && menuAction) {
                if (!idle)
                    m_trace.record(msg->hwnd, u"menu action");
                const auto action = std::exchange(menuAction, {});
                const auto popup = reinterpret_cast<HWND>(msg->lParam);
                action(popup); // May delete this window.
                *result = 0;
                return true;
            }
            return false;
        }
        void closeEvent(QCloseEvent *event) override {
            ++closeRequests;
            event->ignore();
        }

    private:
        MenuTrace &m_trace;
        Q_DISABLE_COPY_MOVE(MenuWindow)
    };

    MenuWindow::~MenuWindow() = default;

    /** @brief Window that runs an action at the first native move after the action is armed. */
    class EffectWindow final : public QWindow {
        Q_OBJECT
    public:
        EffectWindow() = default;
        ~EffectWindow() override;

        std::function<void()> action;
        int moves = 0;
        bool consumeTrigger = false;

    protected:
        bool nativeEvent(const QByteArray &, void *message, qintptr *result) override {
            const auto msg = static_cast<MSG *>(message);
            if (msg->message == WM_WINDOWPOSCHANGING) {
                // Detachment also sends a frame change without a move or a resize.
                const auto pos = reinterpret_cast<const WINDOWPOS *>(msg->lParam);
                if ((pos->flags & (SWP_NOMOVE | SWP_NOSIZE)) == (SWP_NOMOVE | SWP_NOSIZE))
                    return false;
                ++moves;
                if (action) {
                    const auto callback = std::exchange(action, {});
                    callback();
                    if (consumeTrigger) {
                        /*
                         * The old QPA window is destroyed, and Qt must not deliver the native
                         * message to the obsolete receiver.
                         */
                        *result = 0;
                        return true;
                    }
                }
            }
            return false;
        }

    private:
        Q_DISABLE_COPY_MOVE(EffectWindow)
    };

    EffectWindow::~EffectWindow() = default;

}

namespace EffectLifetime {
    /*
     * The first effect of a window that is not a widget moves the window synchronously, and the
     * action runs inside the native call of the effect.
     */
    void effects_data() {
        QwkTest::addScenarios({"delete-chrome", "recreate", "nested-effect", "nested-settings"});
    }

    void effects() {
        if (QwkTest::runInChildProcess())
            return;
        QFETCH(QString, scenario);
        EffectWindow window;
        window.setGeometry(100, 100, 320, 240);
        QPointer<WindowChrome> chrome = WindowChrome::of(&window);
        window.create();
        QVERIFY(lastBackend && lastBackend->windowId());
        const auto generation = lastBackend->generation();
        bool visited = false;
        window.moves = 0;
        window.consumeTrigger = scenario == u"recreate";
        window.action = [&] {
            visited = true;
            if (scenario == u"delete-chrome") {
                delete chrome.data();
            } else if (scenario == u"recreate") {
                window.destroy();
                window.create();
            } else if (scenario == u"nested-effect") {
                chrome->resetEffect();
            } else {
                chrome->setBorderColor(Qt::red);
                chrome->setSystemMenuEnabled(false);
            }
        };
        chrome->setEffect(WindowChrome::Blur);
        QVERIFY(visited); // Reached through a real synchronous Windows call.
        if (scenario == u"delete-chrome") {
            QVERIFY(!chrome);
            // The remaining moves of the workaround do not run after the deletion.
            QCOMPARE(window.moves, 1);
            return;
        }
        QVERIFY(chrome);
        if (scenario == u"recreate") {
            QVERIFY(lastBackend && lastBackend->generation() > generation);
            QCOMPARE(lastBackend->windowId(), window.winId());
            QCOMPARE(chrome->effect(), WindowChrome::Blur);
            QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
        } else if (scenario == u"nested-effect") {
            QCOMPARE(chrome->effect(), WindowChrome::NoEffect);
            QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        } else {
            QCOMPARE(chrome->effect(), WindowChrome::Blur);
            QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
            QVERIFY(!chrome->isSystemMenuEnabled());
        }
        delete chrome.data();
    }

}
namespace CaptionLifetime {

    void outsideLeave() {
        if (QwkTest::runInChildProcess())
            return;

        QWidget owner;
        owner.resize(400, 240);
        QPushButton button(&owner);
        button.setGeometry(100, 100, 120, 50);
        QVERIFY(QWK::WidgetChrome::of(&owner));
        const auto ownerBackend = lastBackend;
        QVERIFY(QwkTest::showAndWait(&owner, 1500));

        QWidget other;
        const auto otherId = reinterpret_cast<HWND>(other.winId());
        QVERIFY(QWK::WidgetChrome::of(&other));
        QVERIFY(lastBackend && lastBackend != ownerBackend);

        QTest::mousePress(owner.windowHandle(), Qt::LeftButton, Qt::NoModifier,
                          button.geometry().center());
        QVERIFY(button.isDown());
        const auto leave = [&button](Backend *backend, HWND hwnd) {
            backend->prepareLeave(QWK::WindowPart::Outside);
            ::SendMessageW(hwnd, WM_NCMOUSELEAVE, 0, 0);
            QCoreApplication::sendPostedEvents(&button, QEvent::MouseButtonRelease);
        };
        // The implicit grab of Qt is process-wide. Only the owner may cancel the press.
        leave(lastBackend, otherId);
        QVERIFY(button.isDown());
        leave(ownerBackend, reinterpret_cast<HWND>(owner.winId()));
        QVERIFY(!button.isDown());
        QTest::mouseRelease(owner.windowHandle(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 80));
    }

    void buttonLeave() {
        if (QwkTest::runInChildProcess())
            return;

        QWidget window;
        QVERIFY(QWK::WidgetChrome::of(&window));
        QVERIFY(QwkTest::showAndWait(&window, 1500));
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        // Start after a filtered WM_MOUSELEAVE with no outstanding client tracking request.
        TRACKMOUSEEVENT tracking = {sizeof(TRACKMOUSEEVENT), TME_CANCEL | TME_LEAVE, hwnd, 0};
        ::TrackMouseEvent(&tracking);
        MSG pending = {};
        while (::PeekMessageW(&pending, hwnd, WM_MOUSELEAVE, WM_MOUSELEAVE, PM_REMOVE)) {
        }
        lastBackend->prepareLeave(QWK::WindowPart::ChromeButton);
        ::SendMessageW(hwnd, WM_NCMOUSELEAVE, 0, 0);
        tracking.dwFlags = TME_QUERY;
        QVERIFY(::TrackMouseEvent(&tracking));
        // Windows posts the leave immediately if the pointer is already outside the client.
        const bool armed = tracking.hwndTrack == hwnd && (tracking.dwFlags & TME_LEAVE) &&
                           !(tracking.dwFlags & TME_NONCLIENT);
        QVERIFY(armed || ::PeekMessageW(&pending, hwnd, WM_MOUSELEAVE, WM_MOUSELEAVE, PM_REMOVE));
    }

}
namespace MenuLifetime {

    void menus_data() {
        QwkTest::addScenarios({"cancel", "cancel-before-idle", "keyboard", "select-close",
                               "alt-space", "right-caption", "right-client", "mouse-command",
                               "double-click", "delete-chrome", "delete-window", "recreate-window",
                               "replace-chrome", "nested"});
    }
    void menus() {
        if (QwkTest::runInChildProcess())
            return;
        QFETCH(QString, scenario);
        MenuTrace trace;
        auto window = std::make_unique<MenuWindow>(trace);
        window->resize(400, 240);
        window->move(150, 150);
        QWidget *titleBar = new QWidget(window.get());
        titleBar->setGeometry(0, 0, 400, 50);
        QWidget *icon = new QWidget(titleBar);
        icon->setGeometry(20, 10, 30, 30);
        QWK::WidgetChrome::setRole(titleBar, WindowChrome::Caption);
        QWK::WidgetChrome::setRole(icon, WindowChrome::WindowIcon);
        const auto hwnd = reinterpret_cast<HWND>(window->winId());
        QPointer<WindowChrome> chrome = QWK::WidgetChrome::of(window.get());
        QVERIFY(QwkTest::showAndWait(window.get(), 1000));
        QCOMPARE(reinterpret_cast<HWND>(window->winId()), hwnd);
        QVERIFY(lastBackend);
        QCOMPARE(lastBackend->windowId(), reinterpret_cast<WId>(hwnd));
        QVERIFY(::IsWindow(hwnd));
        const auto hit = [&] {
            const QPoint local = icon->mapTo(window.get(), QPoint(15, 15));
            const auto dpr = window->devicePixelRatio();
            POINT point = {qRound(local.x() * dpr), qRound(local.y() * dpr)};
            ::ClientToScreen(hwnd, &point);
            const auto pos = MAKELPARAM(point.x, point.y);
            return std::pair(::SendMessageW(hwnd, WM_NCHITTEST, 0, pos), pos);
        };
        auto target = hit();
        QCOMPARE(target.first, LRESULT(HTSYSMENU));
        if (scenario == u"double-click") {
            ::SendMessageW(hwnd, WM_NCLBUTTONDBLCLK, HTSYSMENU, target.second);
            QCoreApplication::processEvents();
            QCOMPARE(window->closeRequests, 1);
            return;
        }

        int visits = 0;
        if (scenario == u"select-close") {
            QVERIFY(::ModifyMenuW(::GetSystemMenu(hwnd, FALSE), SC_CLOSE, MF_BYCOMMAND | MF_STRING,
                                  SC_CLOSE, L"&Z"));
        }
        bool replacementReady = false;
        bool uniqueHighlight = false;
        QImage menuImage;
        const bool checkPaint =
            scenario == u"cancel" && QWK::isWindowsBuildOrGreater(QWK::WindowsBuild::Win11);
        const bool earlyCancel = scenario == u"cancel-before-idle";
        const bool keyboard = scenario == u"keyboard";
        if (checkPaint)
            window->trigger = MenuWindow::Trigger::Idle;
        else if (earlyCancel)
            window->trigger = MenuWindow::Trigger::Cancel;
        else if (keyboard)
            window->trigger = MenuWindow::Trigger::Navigate;
        window->menuAction = [&](HWND popup) {
            ++visits;
            if (keyboard) {
                const HMENU menu = ::GetSystemMenu(hwnd, FALSE);
                int highlighted = 0;
                for (int i = 0; i < ::GetMenuItemCount(menu); ++i) {
                    const auto state = ::GetMenuState(menu, UINT(i), MF_BYPOSITION);
                    QVERIFY(state != UINT(-1));
                    if (state & MF_HILITE)
                        ++highlighted;
                }
                uniqueHighlight = highlighted == 1;
            }
            // PrintWindow forces a repaint and conceals a blank first frame.
            if (checkPaint && ::IsWindow(popup))
                menuImage = window->screen()->grabWindow(reinterpret_cast<WId>(popup)).toImage();
            if (scenario == u"select-close") {
                ::PostMessageW(hwnd, WM_CHAR, L'z', 0);
                return;
            }
            if (scenario == u"delete-chrome") {
                delete chrome.data();
            } else if (scenario == u"replace-chrome") {
                delete chrome.data();
                chrome = QWK::WidgetChrome::of(window.get());
                replacementReady = chrome && lastBackend && lastBackend->windowId();
            } else if (scenario == u"delete-window") {
                window.reset();
            } else if (scenario == u"recreate-window") {
                window->recreate();
            } else if (scenario == u"nested") {
                /*
                 * A second menu request inside the first must not own or clear the hook of the
                 * first, which the checks of the hook state and of a later menu below detect.
                 */
                ::SendMessageW(hwnd, WM_SYSCOMMAND, SC_KEYMENU, VK_SPACE);
            }
            ::EndMenu();
        };
        // Bound the native loop even if the action is not delivered.
        const auto timer =
            ::SetTimer(nullptr, 0, 1500, [](HWND, UINT, UINT_PTR, DWORD) { ::EndMenu(); });
        QVERIFY(timer);
        const auto stopTimer = qScopeGuard([timer] { ::KillTimer(nullptr, timer); });
        if (scenario == u"alt-space" || scenario == u"right-caption" ||
            scenario == u"right-client" || scenario == u"mouse-command") {
            BYTE original[256] = {};
            QVERIFY(::GetKeyboardState(original));
            const auto restore = qScopeGuard([&] { ::SetKeyboardState(original); });
            UINT message = WM_SYSCOMMAND;
            WPARAM key = SC_MOUSEMENU;
            LPARAM position = 0;
            if (scenario == u"alt-space") {
                BYTE pressed[256] = {};
                pressed[VK_MENU] = 0x80;
                QVERIFY(::SetKeyboardState(pressed));
                message = WM_SYSKEYDOWN;
                key = VK_SPACE;
                position = 1 | (1L << 29);
            } else if (scenario != u"mouse-command") {
                const auto ratio = window->devicePixelRatioF();
                POINT caption = {qRound(120 * ratio), qRound(30 * ratio)};
                position = MAKELPARAM(caption.x, caption.y);
                QVERIFY(::ClientToScreen(hwnd, &caption));
                const auto screen = MAKELPARAM(caption.x, caption.y);
                QCOMPARE(::SendMessageW(hwnd, WM_NCHITTEST, 0, screen), LRESULT(HTCAPTION));
                if (scenario == u"right-caption") {
                    message = WM_NCRBUTTONUP;
                    key = HTCAPTION;
                    position = screen;
                } else {
                    message = WM_RBUTTONUP;
                    key = 0;
                }
            }
            // Calling the backend directly excludes the default menu of DefWindowProc.
            LRESULT result = 0;
            chrome->setSystemMenuEnabled(false);
            QVERIFY(!lastBackend->windowProc(hwnd, message, key, position, &result));
            QCOMPARE(visits, 0);
            chrome->resetSystemMenuEnabled();
            QVERIFY(lastBackend->windowProc(hwnd, message, key, position, &result));
        } else if (keyboard) {
            trace.record(hwnd, u"SC_KEYMENU");
            ::SendMessageW(hwnd, WM_SYSCOMMAND, SC_KEYMENU, VK_SPACE);
        } else {
            trace.record(hwnd, u"WM_NCLBUTTONDOWN");
            ::SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTSYSMENU, target.second);
        }
        trace.record(hwnd, u"return");
        QVERIFY2(visits == (earlyCancel ? 0 : 1), qUtf8Printable(trace.events.join(u'\n')));
        if (earlyCancel)
            QVERIFY(window->canceled);
        if (keyboard)
            QVERIFY(uniqueHighlight);
        if (checkPaint) {
            QVERIFY(!menuImage.isNull());
            // Exclude the outline. An empty menu has no contrast between text and background.
            int darkest = 255;
            int lightest = 0;
            for (int y = 10; y < menuImage.height() - 10; ++y) {
                for (int x = 10; x < menuImage.width() - 10; ++x) {
                    const int value = qGray(menuImage.pixel(x, y));
                    darkest = std::min<int>(darkest, value);
                    lightest = std::max<int>(lightest, value);
                }
            }
            QVERIFY(lightest - darkest > 64);
        }
        QCoreApplication::processEvents();
        if (scenario == u"select-close")
            QTRY_COMPARE_WITH_TIMEOUT(window->closeRequests, 1, 500);
        if (scenario == u"replace-chrome")
            QVERIFY(replacementReady);
        if (window && chrome) {
            QVERIFY(lastBackend && lastBackend->iconStateClear());
            // A later independent menu works after the cleanup and the recreation.
            int later = 0;
            window->trigger = MenuWindow::Trigger::Dispatch;
            window->menuAction = [&](HWND) {
                ++later;
                ::EndMenu();
            };
            const auto current = reinterpret_cast<HWND>(window->winId());
            trace.record(current, u"showSystemMenu");
            chrome->showSystemMenu(window->mapToGlobal(QPoint(30, 30)));
            trace.record(current, u"return");
            QVERIFY2(later == 1, qUtf8Printable(trace.events.join(u'\n')));
        }
    }

}
namespace SurfaceLifetime {

    void surfaces_data() {
        QwkTest::addScenarios({"delete-chrome", "delete-window", "native-recreate"});
    }
    void surfaces() {
        if (QwkTest::runInChildProcess())
            return;
        QFETCH(QString, scenario);
        // The final surface destruction emits windowIdChanged while the callback is connected.
        int notifications = 0;
        QList<WId> ids;
        auto window = std::make_unique<QWindow>();
        window->resize(300, 200);
        QPointer<WindowChrome> chrome = WindowChrome::of(window.get());
        window->create();
        QVERIFY(lastBackend && lastBackend->windowId());
        QPointer<QWK::PlatformBackend> backend(lastBackend);
        QObject context;
        QObject::connect(backend, &QWK::PlatformBackend::windowIdChanged, &context, [&](WId winId) {
            ++notifications;
            ids.append(winId);
            if (winId)
                return;
            if (scenario == u"delete-chrome") {
                delete chrome.data();
            } else if (scenario == u"delete-window") {
                // The window is deleted after its destroy() has returned.
                QMetaObject::invokeMethod(
                    &context, [&window] { window.reset(); }, Qt::QueuedConnection);
            }
        });
        window->destroy(); // Real Windows QPA surface teardown.
        QCOMPARE(notifications, 1);
        QCOMPARE(ids, QList<WId>({0}));
        if (scenario == u"delete-chrome") {
            QVERIFY(!chrome);
            QVERIFY(!backend);
            window->create();
            QVERIFY(!WindowChrome::find(window.get()));
            return;
        }
        if (scenario == u"delete-window") {
            QTRY_VERIFY(!window);
            QVERIFY(!chrome);
            return;
        }
        window->create();
        QCOMPARE(notifications, 2);
        QCOMPARE(ids.constLast(), window->winId());
        QCOMPARE(backend->windowId(), window->winId());
    }

}
class WindowLifetimeTest final : public QObject {
    Q_OBJECT
public:
    WindowLifetimeTest() = default;
    ~WindowLifetimeTest() override;

private Q_SLOTS:
    void effects_data() {
        EffectLifetime::effects_data();
    }
    void effects() {
        EffectLifetime::effects();
    }
    void outsideLeave() {
        CaptionLifetime::outsideLeave();
    }
    void buttonLeave() {
        CaptionLifetime::buttonLeave();
    }
    void menus_data() {
        MenuLifetime::menus_data();
    }
    void menus() {
        MenuLifetime::menus();
    }
    void surfaces_data() {
        SurfaceLifetime::surfaces_data();
    }
    void surfaces() {
        SurfaceLifetime::surfaces();
    }

private:
    Q_DISABLE_COPY_MOVE(WindowLifetimeTest)
};

WindowLifetimeTest::~WindowLifetimeTest() = default;

int main(int argc, char **argv) {
    ::SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    QApplication app(argc, argv);
    int result = 0;
    {
        const QWK::BackendOverride selection(backendDescriptor);
        result = QwkTest::runWindowTest<WindowLifetimeTest>(app);
    }
    for (auto page : std::as_const(retiredPages))
        ::VirtualFree(page, 0, MEM_RELEASE);
    return result;
}

#include "tst_win32lifetime.moc"
