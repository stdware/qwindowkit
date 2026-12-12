/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32frame_p.h"

#include <QtGui/QGuiApplication>

#include <QtGui/QStyleHints>
#include <QtGui/private/qhighdpiscaling_p.h>

#include <memory>
#include <optional>
#include <utility>

#include "backendregistry_p.h"
#include "qwkglobal_p.h"
#include "qwkwindowsextra_p.h"
#include "win32windowprochook_p.h"
#include "windowchrome_p.h"

using namespace Qt::StringLiterals;

namespace QWK {
    /**
     * @brief Progress of a click on the window icon, which opens the system menu.
     *
     * A double click on the icon closes the window, as the system title bar does.
     */
    enum IconButtonClickLevelFlag : int {
        IconButtonClicked = 1 << 0,
        IconButtonDoubleClicked = 1 << 1,
        IconButtonTriggersClose = 1 << 2,
    };

    /*
     * Returns false if the user cancels the menu or the window is replaced while the menu is open,
     * and true otherwise.
     */
    static bool showNativeMenu(PlatformBackend *backend, HWND hWnd, const POINT &pos,
                               const bool fixedSize) {
        Q_ASSERT(hWnd);
        const ManagedWindowGuard guard(backend, hWnd);
        HMENU hMenu = ::GetSystemMenu(hWnd, FALSE);
        if (!hMenu) {
            /*
             * The window has no system menu, most likely because it lacks WS_SYSMENU. The case is
             * not an error, and the function returns early.
             */
            return true;
        }

        const auto windowStyles = ::GetWindowLongPtrW(hWnd, GWL_STYLE);
        const bool allowMaximize = windowStyles & WS_MAXIMIZEBOX;
        const bool allowMinimize = windowStyles & WS_MINIMIZEBOX;

        const bool maxOrFull = isMaximized(hWnd) || isFullScreen(hWnd);
        ::EnableMenuItem(hMenu, SC_CLOSE, (MF_BYCOMMAND | MFS_ENABLED));
        ::EnableMenuItem(
            hMenu, SC_MAXIMIZE,
            (MF_BYCOMMAND |
             ((maxOrFull || fixedSize || !allowMaximize) ? MFS_DISABLED : MFS_ENABLED)));
        ::EnableMenuItem(
            hMenu, SC_RESTORE,
            (MF_BYCOMMAND |
             ((maxOrFull && !fixedSize && allowMaximize) ? MFS_ENABLED : MFS_DISABLED)));
        ::EnableMenuItem(hMenu, SC_MINIMIZE,
                         (MF_BYCOMMAND | (allowMinimize ? MFS_ENABLED : MFS_DISABLED)));
        ::EnableMenuItem(hMenu, SC_SIZE,
                         (MF_BYCOMMAND | ((maxOrFull || fixedSize) ? MFS_DISABLED : MFS_ENABLED)));
        ::EnableMenuItem(hMenu, SC_MOVE, (MF_BYCOMMAND | (maxOrFull ? MFS_DISABLED : MFS_ENABLED)));

        /*
         * The default menu item appears in bold. A menu has at most one default item, and the item
         * ID UINT_MAX clears the default item.
         */
        UINT defaultItemId = UINT_MAX;
        if (isWindowsBuildOrGreater(WindowsBuild::Win11)) {
            if (maxOrFull) {
                defaultItemId = SC_RESTORE;
            } else {
                defaultItemId = SC_MAXIMIZE;
            }
        }
        if (defaultItemId == UINT_MAX) {
            defaultItemId = SC_CLOSE;
        }
        ::SetMenuDefaultItem(hMenu, defaultItemId, FALSE);

        /*
         * On Windows 11 the animated popup can remain entirely white until the next repaint,
         * even with the correct menu theme. Disable animation for this popup only.
         * TrackPopupMenu owns the selection. HiliteMenuItem previously highlighted Restore
         * without selecting it, so navigating up from Alt+Space highlighted Close as well.
         */
        const UINT animation = isWindowsBuildOrGreater(WindowsBuild::Win11) ? TPM_NOANIMATION : 0;
        const auto result = ::TrackPopupMenu(
            hMenu,
            (TPM_RETURNCMD | (QGuiApplication::isRightToLeft() ? TPM_RIGHTALIGN : TPM_LEFTALIGN) |
             TPM_RIGHTBUTTON | animation),
            pos.x, pos.y, 0, hWnd, nullptr);

        if (!guard.isCurrent()) [[unlikely]]
            return false;

        if (!result) {
            // The user canceled the menu.
            return false;
        }

        // The command that the user chose is sent to the window.
        ::PostMessageW(hWnd, WM_SYSCOMMAND, result, 0);
        return true;
    }

    /**
     * @brief Sets the preferred menu theme of the process to the color scheme of Qt.
     *
     * The system menu is a native menu of the process, whose theme Windows takes from the
     * preferred app mode and not from the window. Qt sets the dark frame of DWM but not the
     * preferred app mode. Windows 10 1809 has no preferred app mode and only allows the dark
     * menus, which it then uses if the system theme is dark.
     */
    void Win32SystemMenu::updateTheme() {
        const DynamicApis &apis = DynamicApis::instance();
        if (!apis.pFlushMenuThemes)
            return;
        const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
        if (apis.pSetPreferredAppMode) {
            switch (scheme) {
                case Qt::ColorScheme::Dark:
                    apis.pSetPreferredAppMode(PreferredAppMode::Dark);
                    break;
                case Qt::ColorScheme::Light:
                    apis.pSetPreferredAppMode(PreferredAppMode::Light);
                    break;
                default:
                    apis.pSetPreferredAppMode(PreferredAppMode::Default);
                    break;
            }
        } else if (apis.pAllowDarkModeForApp) {
            apis.pAllowDarkModeForApp(scheme == Qt::ColorScheme::Dark);
        } else {
            return;
        }
        apis.pFlushMenuThemes();
    }

    Win32SystemMenu::~Win32SystemMenu() = default;
    void Win32SystemMenu::show(const QPoint &pos) {
        const auto window = m_backend->window();
        if (!m_backend->windowId() || !window)
            return;
        auto hWnd = reinterpret_cast<HWND>(m_backend->windowId());
        const QPoint nativeGlobalPos = QHighDpi::toNativeGlobalPosition(pos, window);
        std::ignore = showNativeMenu(m_backend, hWnd, qpoint2point(nativeGlobalPos),
                                     m_backend->host()->isHostSizeFixed());
    }

    void Win32SystemMenu::iconPress(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam,
                                    LRESULT *result) {
        const ManagedWindowGuard guard(m_backend, hWnd);
        if (iconButtonClickLevel == 0) {
            /*
             * Windows sends WM_SYSCOMMAND with SC_MOUSEMENU and runs a
             * nested event loop until the menu closes, which blocks the
             * current control flow.
             */
            iconButtonClickTime = ::GetTickCount64();
            *result = ::DefWindowProcW(hWnd, message, wParam, lParam);
            if (!guard.isCurrent()) [[unlikely]]
                return;
            iconButtonClickTime = 0;
            if (iconButtonClickLevel & IconButtonTriggersClose) {
                ::PostMessageW(hWnd, WM_SYSCOMMAND, SC_CLOSE, 0);
            }
            if (iconButtonClickLevel & IconButtonDoubleClicked) {
                iconButtonClickLevel = 0;
            }
            /*
             * In the other cases, iconButtonClickLevel is not reset,
             * because a nonzero value implies that another WM_NCLBUTTONDOWN
             * follows.
             */
        } else {
            iconButtonClickLevel = 0;
        }
    }

    /** @brief Thread mouse hook scoped to an icon menu loop. */
    class MenuMouseObserver final {
    public:
        MenuMouseObserver() = default;
        ~MenuMouseObserver();
        void install() {
            if (active)
                return;
            hook = ::SetWindowsHookExW(WH_MOUSE, callback, nullptr, ::GetCurrentThreadId());
            if (hook)
                active = this;
        }
        [[nodiscard]] bool installed() const {
            return hook != nullptr;
        }
        std::optional<POINT> position = std::nullopt;
        bool doubleClicked = false;

    private:
        HHOOK hook = nullptr;
        static inline thread_local MenuMouseObserver *active = nullptr;
        static LRESULT CALLBACK callback(int nCode, WPARAM wParam, LPARAM lParam);
        Q_DISABLE_COPY_MOVE(MenuMouseObserver)
    };
    MenuMouseObserver::~MenuMouseObserver() {
        if (hook) {
            active = nullptr;
            ::UnhookWindowsHookEx(hook);
        }
    }
    LRESULT CALLBACK MenuMouseObserver::callback(int nCode, WPARAM wParam, LPARAM lParam) {
        if (active && nCode >= 0) {
            switch (wParam) {
                case WM_LBUTTONDBLCLK:
                    active->doubleClicked = true;
                    Q_FALLTHROUGH();
                case WM_LBUTTONDOWN: {
                    const auto mouseStruct = reinterpret_cast<const MOUSEHOOKSTRUCT *>(lParam);
                    if (mouseStruct) {
                        active->position = mouseStruct->pt;
                    }
                    break;
                }
                default:
                    break;
            }
        }
        return ::CallNextHookEx(nullptr, nCode, wParam, lParam);
    }

    bool Win32SystemMenu::handle(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam,
                                 LRESULT *result) {
        Q_ASSERT(hWnd);
        Q_ASSERT(result);
        const auto nativeGlobalPosFromKeyboard = [hWnd]() -> POINT {
            const bool maxOrFull = isMaximized(hWnd) || isFullScreen(hWnd);
            const int frameSize = resizeBorderThickness(hWnd);
            const int horizontalOffset = ((maxOrFull || !isSystemBorderEnabled()) ? 0 : frameSize);
            const auto verticalOffset = [hWnd, maxOrFull, frameSize]() -> int {
                const int captionHeight = titleBarHeight(hWnd);
                if (!isSystemBorderEnabled()) {
                    return captionHeight;
                }
                if (isWindowsBuildOrGreater(WindowsBuild::Win11)) {
                    if (maxOrFull) {
                        return (captionHeight + frameSize);
                    }
                    return captionHeight;
                }
                if (maxOrFull) {
                    return captionHeight;
                }
                return captionHeight - frameSize;
            }();
            RECT windowPos = {};
            ::GetWindowRect(hWnd, &windowPos);
            return {static_cast<LONG>(windowPos.left + horizontalOffset),
                    static_cast<LONG>(windowPos.top + verticalOffset)};
        };
        bool shouldShowSystemMenu = false;
        POINT nativeGlobalPos = {};
        const auto requestMenuAtCaption = [&] {
            shouldShowSystemMenu = true;
            nativeGlobalPos = nativeGlobalPosFromKeyboard();
        };

        switch (message) {
            case WM_RBUTTONUP: {
                const POINT nativeLocalPos = messagePosition(lParam);
                const QPoint qtScenePos = QHighDpi::fromNativeLocalPosition(
                    point2qpoint(nativeLocalPos), m_backend->window());
                const auto isCurrent = m_backend->attachmentGuard();
                const WindowChrome::Role role = m_backend->host()->roleAt(qtScenePos);
                if (!isCurrent()) [[unlikely]]
                    return false;
                if (role == WindowChrome::Caption || role == WindowChrome::WindowIcon) {
                    shouldShowSystemMenu = true;
                    nativeGlobalPos = nativeLocalPos;
                    ::ClientToScreen(hWnd, &nativeGlobalPos);
                }
                break;
            }
            case WM_NCRBUTTONUP: {
                if (wParam == HTCAPTION) {
                    shouldShowSystemMenu = true;
                    nativeGlobalPos = messagePosition(lParam);
                }
                break;
            }
            case WM_SYSCOMMAND: {
                const auto command = wParam & 0xFFF0;
                if (command == SC_MOUSEMENU || (command == SC_KEYMENU && lParam == VK_SPACE))
                    requestMenuAtCaption();
                break;
            }
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN: {
                const bool altPressed = ((wParam == VK_MENU) || (::GetKeyState(VK_MENU) < 0));
                const bool spacePressed = ((wParam == VK_SPACE) || (::GetKeyState(VK_SPACE) < 0));
                if (altPressed && spacePressed)
                    requestMenuAtCaption();
                break;
            }
            default:
                break;
        }

        if (shouldShowSystemMenu) {
            const ManagedWindowGuard guard(m_backend, hWnd);
            MenuMouseObserver mouse;
            // A click on the icon button opens the menu.
            if (iconButtonClickTime > 0) {
                // The menu opens below the caption, as the menu of the native icon button does.
                POINT menuPos = {0, static_cast<LONG>(titleBarHeight(hWnd))};
                const QRect captionRect = m_backend->host()->roleRect(WindowChrome::Caption);
                if (!captionRect.isEmpty()) {
                    menuPos.y =
                        QHighDpi::toNativeLocalPosition(
                            QPoint(0, captionRect.y() + captionRect.height()), m_backend->window())
                            .y();
                }
                ::ClientToScreen(hWnd, &menuPos);
                nativeGlobalPos = menuPos;

                mouse.install();
            }
            bool res = showNativeMenu(m_backend, hWnd, nativeGlobalPos,
                                      m_backend->host()->isHostSizeFixed());

            // The cleanup guard owns the hook independently of the lifetime of the backend.
            *result = FALSE;
            if (!guard.isCurrent()) [[unlikely]]
                return true;

            // The recorded click is checked before the scope guard uninstalls the hook.
            if (mouse.installed()) {
                // Emulation of the behavior of the native icon button
                if (!res && mouse.position.has_value()) {
                    POINT nativeLocalPos = mouse.position.value();
                    ::ScreenToClient(hWnd, &nativeLocalPos);
                    const auto role =
                        Win32CaptionInput::hitTestRoleAt(m_backend, point2qpoint(nativeLocalPos));
                    if (!role) [[unlikely]]
                        return false;
                    if (role == WindowChrome::WindowIcon) {
                        iconButtonClickLevel |= IconButtonClicked;
                        if (::GetTickCount64() - iconButtonClickTime <= ::GetDoubleClickTime()) {
                            iconButtonClickLevel |= IconButtonTriggersClose;
                        }
                    }
                }

                if (mouse.doubleClicked) {
                    iconButtonClickLevel |= IconButtonDoubleClicked;
                }
            }

            /*
             * The platform plugin of Qt handles the system menu separately and assumes the native
             * frame, which the window no longer has. The handler returns early, so that the
             * handling of Qt does not run.
             */
            *result = FALSE;
            return true;
        }
        return false;
    }

}
