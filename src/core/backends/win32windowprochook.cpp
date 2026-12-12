/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32windowprochook_p.h"

#include <QtCore/QAbstractEventDispatcher>
#include <QtCore/QHash>
#include <QtCore/QScopeGuard>

#include <QtGui/qpa/qplatformwindow.h>
#include <QtGui/qpa/qwindowsysteminterface.h>

#include <QWKCore/private/nativeeventfilter_p.h>

#include <utility>

#include "qwkwindowsextra_p.h"

namespace QWK {

    /** @brief Registry entry of a window whose window procedure is hooked. */
    struct ManagedWindow final {
        /** @brief Backend of the window, or @c nullptr after the backend is destroyed. */
        QPointer<Win32Backend> backend;

        /** @brief Window procedure that the hook replaced and calls for unhandled messages. */
        WNDPROC previousProc = nullptr;

        /** @brief Whether the window is handling @c WM_NCDESTROY. */
        bool destroying = false;
    };

    /*
     * An inactive entry is kept while a later subclass still calls the hooked procedure. An active
     * dispatch frame also keeps the entry across its removal and across reentrant messages.
     */
    using WndProcHash = QHash<HWND, std::shared_ptr<ManagedWindow>>;
    Q_GLOBAL_STATIC_WITH_ARGS(WndProcHash, g_wndProcHash, ())

    ManagedWindowGuard::ManagedWindowGuard(PlatformBackend *backend, HWND hwnd)
        : backend(backend), window(backend->window()), hwnd(hwnd),
          generation(backend->generation()), entry(g_wndProcHash->value(hwnd)) {
    }

    ManagedWindowGuard::~ManagedWindowGuard() = default;

    bool ManagedWindowGuard::isCurrent() const {
        return backend && backend->generation() == generation && window && entry &&
               !entry->destroying && entry->backend == backend &&
               g_wndProcHash->value(hwnd) == entry && backend->window() == window &&
               backend->windowId() == reinterpret_cast<WId>(hwnd) && ::IsWindow(hwnd);
    }

    /**
     * @brief Returns whether a message is an input message that
     *        @c QEventDispatcherWin32::processEvents() passes to the native event filters itself.
     */
    [[nodiscard]] static inline constexpr bool isInputMessage(UINT m) {
        switch (m) {
            case WM_IME_STARTCOMPOSITION:
            case WM_IME_ENDCOMPOSITION:
            case WM_IME_COMPOSITION:
            case WM_INPUT:
            case WM_TOUCH:
            case WM_MOUSEHOVER:
            case WM_MOUSELEAVE:
            case WM_NCMOUSEHOVER:
            case WM_NCMOUSELEAVE:
            case WM_SIZING:
            case WM_MOVING:
            case WM_SYSCOMMAND:
            case WM_COMMAND:
            case WM_DWMNCRENDERINGCHANGED:
            case WM_PAINT:
                return true;
            default:
                break;
        }
        return (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) ||
               (m >= WM_NCMOUSEMOVE && m <= WM_NCXBUTTONDBLCLK) ||
               (m >= WM_KEYFIRST && m <= WM_KEYLAST);
    }

    /**
     * @brief Returns the result of the first native filter to consume the message, or the
     *        result of the window procedure if no filter consumes it.
     *
     * QEventDispatcherWin32 delivers input messages to application filters directly. Filtering
     * them again here would duplicate delivery (QTBUG-67095).
     * https://github.com/qt/qtbase/blob/e26a87f1ecc40bc8c6aa5b889fce67410a57a702/src/plugins/platforms/windows/qwindowscontext.cpp#L1025
     */
    [[nodiscard]] static LRESULT forwardFilteredEvent(const ManagedWindowGuard &guard,
                                                      QWindow *window, MSG msg, LRESULT result) {
        const auto type = nativeEventType();
        qintptr filtered = result;
        if (!isInputMessage(msg.message)) {
            const auto dispatcher = QAbstractEventDispatcher::instance();
            if (dispatcher && dispatcher->filterNativeEvent(type, &msg, &filtered))
                return LRESULT(filtered);
            if (!guard.isCurrent()) [[unlikely]]
                return result;
        }
        const auto platformWindow = window->handle();
        filtered = result;
        if (platformWindow && QWindowSystemInterface::handleNativeEvent(platformWindow->window(),
                                                                        type, &msg, &filtered))
            return LRESULT(filtered);
        return result;
    }

    /*
     * https://github.com/qt/qtbase/blob/e26a87f1ecc40bc8c6aa5b889fce67410a57a702/src/plugins/platforms/windows/qwindowscontext.cpp#L1556
     *
     * QWindowsContext::windowsProc() passes the messages to all global native event filters. The
     * hooked window procedure has already handled some of them, which Qt does not know, and Qt
     * would call DefWindowProc() for them. A global native event filter therefore forwards the
     * result of the hooked procedure, which tells Qt whether a message was handled. Qt handles
     * window messages only in the main thread, which makes the global state safe.
     */
    class WindowsNativeEventFilter final : public AppNativeEventFilter {
    public:
        WindowsNativeEventFilter();
        ~WindowsNativeEventFilter() override;

        struct MessageContext final {
            QPointer<Win32Backend> backend;
            HWND hwnd;
            UINT message;
            WPARAM wParam;
            LPARAM lParam;
            quint64 generation;
        };

        bool nativeEventFilter([[maybe_unused]] const QByteArray &eventType, void *message,
                               qintptr *result) override {
            // Qt passes null pointers on some machines.
            if (!result || !message) [[unlikely]] {
                return false;
            }

            auto msg = static_cast<const MSG *>(message);
            switch (msg->message) {
                case WM_NCCALCSIZE: {
                    /*
                     * https://github.com/qt/qtbase/blob/e26a87f1ecc40bc8c6aa5b889fce67410a57a702/src/plugins/platforms/windows/qwindowscontext.cpp#L1546
                     *
                     * Qt reads the unprocessed data of WM_NCCALCSIZE, therefore the message is
                     * processed after Qt has read it.
                     *
                     * Only the message of the managed window itself is handled. While its hooked
                     * window procedure is on the stack, Qt can lay out the widgets synchronously,
                     * for example when Windows maximizes or restores the window after a double
                     * click on the caption, Win+Up or snapping, and native child windows then
                     * receive WM_NCCALCSIZE as well. These windows keep the default handling,
                     * because the frame adjustments of the top-level window would otherwise shift
                     * their client area.
                     *
                     * See https://github.com/stdware/qwindowkit/issues/256
                     */
                    const auto frame = currentMessage;
                    const auto backend = frame ? frame->backend.data() : nullptr;
                    const auto entry = g_wndProcHash->value(msg->hwnd);
                    if (backend && frame->generation == backend->generation() &&
                        frame->hwnd == msg->hwnd && frame->message == msg->message &&
                        frame->wParam == msg->wParam && frame->lParam == msg->lParam && entry &&
                        !entry->destroying && entry->backend == backend && backend->window() &&
                        backend->windowId() == reinterpret_cast<WId>(msg->hwnd)) {
                        LRESULT res;
                        if (backend->frame().calculateSize(msg->hwnd, msg->message, msg->wParam,
                                                           msg->lParam, &res)) {
                            *result = decltype(*result)(res);
                            return true;
                        }
                    }
                    break;
                }

                    /*
                     * case WM_NCHITTEST: {
                     *     // The child window must return HTTRANSPARENT when processing
                     *     // WM_NCHITTEST for the parent window to receive WM_NCHITTEST.
                     *     if (!currentMessage || !currentMessage->backend) {
                     *         auto rootHWnd = ::GetAncestor(msg->hwnd, GA_ROOT);
                     *         if (rootHWnd != msg->hwnd) {
                     *             if (auto backend = g_wndProcHash->value(rootHWnd)) {
                     *                 *result = HTTRANSPARENT;
                     *                 return true;
                     *             }
                     *         }
                     *     }
                     *     break;
                     * }
                     */
            }
            return false;
        }

        static inline WindowsNativeEventFilter *instance = nullptr;
        /*
         * Points into the stack of the synchronous window procedure. Each frame has its own guarded
         * backend, therefore a nested message cannot overwrite or revive the owner of an outer
         * frame.
         */
        static inline const MessageContext *currentMessage = nullptr;

        static inline void install() {
            if (instance) {
                return;
            }
            instance = new WindowsNativeEventFilter();
        }

        static inline void uninstall() {
            if (!instance) {
                return;
            }
            delete std::exchange(instance, nullptr);
        }

    private:
        Q_DISABLE_COPY_MOVE(WindowsNativeEventFilter)
    };

    WindowsNativeEventFilter::WindowsNativeEventFilter() = default;

    WindowsNativeEventFilter::~WindowsNativeEventFilter() = default;

    /*
     * https://github.com/qt/qtbase/blob/e26a87f1ecc40bc8c6aa5b889fce67410a57a702/src/plugins/platforms/windows/qwindowscontext.cpp#L1025
     * Qt filters some messages before it passes the remaining messages to the event dispatcher.
     * The Snap Layout of Windows 11 requires the handling of non-client messages that this
     * filtering removes, and the platform plugin of Qt offers no way to change the filtering.
     * QWindowKit therefore replaces the window procedure of the Qt windows. The hooked procedure
     * receives every message before Qt, rebuilds the MSG structure, and passes it to the window
     * backend. The system menu does not depend on the native implementation, therefore its
     * handling is separate and always takes place in this procedure.
     *
     * Event flow of Qt without the hook:
     *      [Entry]             Windows Message Queue
     *                          |
     *      [Qt Window Proc]    qwindowscontext.cpp#L1547: qWindowsWndProc()
     *                              ```
     *                              const bool handled = QWindowsContext::instance()->windowsProc
     *                                  (hwnd, message, et, wParam, lParam, &result,
     *                                  &platformWindow);
     *                              ```
     *                          |
     *      [Non-Input Filter]  qwindowscontext.cpp#L1025: QWindowsContext::windowsProc()
     *                              ```
     *                              if (!isInputMessage(msg.message) &&
     *                                  filterNativeEvent(&msg, result))
     *                                  return true;
     *                              ```
     *                          |
     *      [User Filter]       qwindowscontext.cpp#L1588: QWindowsContext::windowsProc()
     *                              ```
     *                              QAbstractEventDispatcher *dispatcher =
     *                              QAbstractEventDispatcher::instance();
     *                              qintptr filterResult = 0;
     *                              if (dispatcher &&
     *                              dispatcher->filterNativeEvent(nativeEventType(), msg,
     *                              &filterResult)) {
     *                                  *result = LRESULT(filterResult);
     *                                  return true;
     *                              }
     *                              ```
     *                          |
     *      [Extra work]        The rest of QWindowsContext::windowsProc() and qWindowsWndProc()
     *
     * The global native event filters receive only the non-input messages. Every message reaches
     * QWidget::nativeEvent() of the widget as a local filter, which would require a class derived
     * from QWidget of the application. The window procedure is hooked instead, so that neither
     * restriction applies.
     */

    extern "C" LRESULT QT_WIN_CALLBACK QWKHookedWndProc(HWND hWnd, UINT message, WPARAM wParam,
                                                        LPARAM lParam) {
        Q_ASSERT(hWnd);
        if (!hWnd) {
            return FALSE;
        }

        const auto entry = g_wndProcHash->value(hWnd);
        const WindowsNativeEventFilter::MessageContext frame{
            entry && !entry->destroying && message != WM_NCDESTROY ? entry->backend
                                                                   : QPointer<Win32Backend>{},
            hWnd,
            message,
            wParam,
            lParam,
            entry && entry->backend ? entry->backend->generation() : 0};
        const auto previousMessage = WindowsNativeEventFilter::currentMessage;
        WindowsNativeEventFilter::currentMessage = &frame;
        const auto contextCleaner = qScopeGuard(
            [previousMessage] { WindowsNativeEventFilter::currentMessage = previousMessage; });
        if (!entry) {
            return ::DefWindowProcW(hWnd, message, wParam, lParam);
        }
        const auto previousProc = entry->previousProc;
        // WM_NCDESTROY always reaches the original procedure chain, also after the backend is gone.
        if (message == WM_NCDESTROY) {
            entry->destroying = true;
            const auto cleanup = qScopeGuard([hWnd, entry] {
                if (g_wndProcHash->value(hWnd) == entry) {
                    g_wndProcHash->remove(hWnd);
                }
                if (g_wndProcHash->isEmpty()) {
                    WindowsNativeEventFilter::uninstall();
                }
            });
            return ::CallWindowProcW(previousProc, hWnd, message, wParam, lParam);
        }

        // The QWindow can be destroyed before the WinIdChange event arrives.
        auto backend = entry->backend.data();
        if (!backend || !backend->window()) {
            return ::CallWindowProcW(previousProc, hWnd, message, wParam, lParam);
        }

        /*
         * Qt processes WM_NCCALCSIZE itself, therefore the message is forwarded immediately and
         * handled in the native event filter.
         */
        if (message == WM_NCCALCSIZE) {
            return ::CallWindowProcW(previousProc, hWnd, message, wParam, lParam);
        }

        // The hooked procedure runs first, and its result is saved.
        const ManagedWindowGuard guard(backend, hWnd);
        LRESULT result = 0;
        const bool handled = backend->windowProc(hWnd, message, wParam, lParam, &result);
        if (!guard.isCurrent()) [[unlikely]] {
            /*
             * A callback has destroyed or replaced the backend. A message that the backend has not
             * handled still reaches Qt while the window exists, because Qt depends on messages
             * such as WM_SIZE and WM_WINDOWPOSCHANGED.
             */
            if (handled || !::IsWindow(hWnd))
                return result;
            return ::CallWindowProcW(previousProc, hWnd, message, wParam, lParam);
        }
        if (handled) {
            /*
             * https://github.com/stdware/qwindowkit/issues/45
             * The message is forwarded to the native event filters of the application, which can
             * require some of the messages.
             */
            return forwardFilteredEvent(guard, backend->window(),
                                        createMessageBlock(hWnd, message, wParam, lParam), result);
        }

        // Dispatch continues.
        return ::CallWindowProcW(previousProc, hWnd, message, wParam, lParam);
    }

    bool Win32WindowProcHook::install(HWND hWnd, Win32Backend *backend) {
        Q_ASSERT(hWnd);
        Q_ASSERT(backend);

        auto entry = g_wndProcHash->value(hWnd);
        if (entry) {
            /*
             * The hooked procedure is already part of the chain of this HWND. Installing it again
             * over a later subclass would create a cycle in the chain.
             */
            if (entry->destroying || (entry->backend && entry->backend != backend)) {
                qWarning("QWindowKit: window already managed or being destroyed");
                return false;
            }
        } else {
            entry = std::make_shared<ManagedWindow>();
            ::SetLastError(ERROR_SUCCESS);
            entry->previousProc = reinterpret_cast<WNDPROC>(::SetWindowLongPtrW(
                hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(QWKHookedWndProc)));
            if (!entry->previousProc) {
                qWarning("QWindowKit: failed to subclass window (error %lu)", ::GetLastError());
                return false;
            }
            g_wndProcHash->insert(hWnd, entry);
        }
        entry->backend = backend;

        // Installation of the global native event filter
        WindowsNativeEventFilter::install();
        return true;
    }

    void Win32WindowProcHook::uninstall(HWND hWnd, Win32Backend *backend) {
        Q_ASSERT(hWnd);

        const auto entry = g_wndProcHash->value(hWnd);
        // An old backend must not remove a new registration for a reused HWND.
        if (!entry || entry->backend != backend)
            return;
        entry->backend = nullptr;

        /*
         * A later subclass is never unlinked. The original procedure remains available until the
         * hook can be removed, or until WM_NCDESTROY retires the entry of this HWND.
         */
        if (!::IsWindow(hWnd)) {
            g_wndProcHash->remove(hWnd);
        } else if (!entry->destroying && reinterpret_cast<WNDPROC>(::GetWindowLongPtrW(
                                             hWnd, GWLP_WNDPROC)) == QWKHookedWndProc) {
            ::SetLastError(ERROR_SUCCESS);
            if (::SetWindowLongPtrW(hWnd, GWLP_WNDPROC,
                                    reinterpret_cast<LONG_PTR>(entry->previousProc))) {
                g_wndProcHash->remove(hWnd);
            } else {
                qWarning("QWindowKit: failed to restore window procedure (error %lu)",
                         ::GetLastError());
            }
        }

        // The event filter is removed after all windows are destroyed.
        if (g_wndProcHash->empty()) {
            WindowsNativeEventFilter::uninstall();
        }
    }

}
