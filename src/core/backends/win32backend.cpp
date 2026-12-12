/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32backend_p.h"

#include <QtGui/QGuiApplication>

#include <QtGui/QStyleHints>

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
    /** @brief Recalculates the frame and preserves the client size of a normal window. */
    static void changeFrame(HWND hwnd, bool managed) {
        constexpr UINT flags =
            SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED;
        RECT client = {};
        RECT frame = {};
        if (isWindowNoState(hwnd) && ::GetClientRect(hwnd, &client) &&
            ::GetWindowRect(hwnd, &frame)) {
            /*
             * Keeping the outer size used to add the old caption to the client area on attachment
             * and subtract it on detachment. The managed system frame retains the sides and bottom.
             * The Windows 11 offset of both horizontal edges leaves the client height unchanged.
             */
            RECT next = frame;
            if (!managed || isSystemBorderEnabled()) {
                ::DefWindowProcW(hwnd, WM_NCCALCSIZE, FALSE, reinterpret_cast<LPARAM>(&next));
                if (managed)
                    next.top = frame.top;
            }
            const int width = RECT_WIDTH(client) + RECT_WIDTH(frame) - RECT_WIDTH(next);
            const int height = RECT_HEIGHT(client) + RECT_HEIGHT(frame) - RECT_HEIGHT(next);
            /*
             * During WM_WINDOWPOSCHANGING, Qt still adds the old margins to the size constraints.
             * Qt records the new margins only after WM_NCCALCSIZE. Suppress the former message
             * for this frame conversion, which already preserves the constrained client size.
             */
            ::SetWindowPos(hwnd, nullptr, 0, 0, width, height, flags | SWP_NOSENDCHANGING);
        } else {
            ::SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, flags | SWP_NOSIZE);
        }
    }

    Win32Backend::Win32Backend(BackendContext context, std::unique_ptr<Win32DwmApi> dwm)
        : PlatformBackend(context), m_dwm(std::move(dwm)) {
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
                [] { Win32SystemMenu::updateTheme(); });
    }

    Win32Backend::~Win32Backend() {
        detach();
    }

    void Win32Backend::showSystemMenu(const QPoint &pos) {
        m_menu.show(pos);
    }
    QColor Win32Backend::windows10BorderColor() const {
        return m_appearance.windows10BorderColor();
    }
    void Win32Backend::drawWindows10BorderNative() {
        m_appearance.drawWindows10BorderNative();
    }
    qreal Win32Backend::drawnBorderRadius() const {
        return m_appearance.drawnBorderRadius();
    }
    void Win32Backend::setDrawnBorderVisible(bool visible) {
        m_appearance.setDrawnBorderVisible(visible);
    }
    Windows10Border::~Windows10Border() = default;

    bool Win32Backend::isWindows10BorderNeeded() const {
        return isSystemBorderEnabled() && !isWindowsBuildOrGreater(WindowsBuild::Win11);
    }

    void Win32Backend::setWindows10BorderActive(bool active) {
        if (!windowId())
            return;
        m_frameMargins.setWindows10BorderInactive(!active);
        refreshBorderMargins();
    }

    void Win32Backend::setWindows10BorderPainted(bool painted) {
        if (m_frameMargins.setPainted(painted))
            refreshBorderMargins();
    }

    void Win32Backend::refreshBorderMargins() {
        if (windowId() && m_effects.activeEffect() == WindowChrome::NoEffect)
            m_frameMargins.applyBase();
    }

    void Win32Backend::attached() {
        m_dwm->bind(windowId());
        m_frameMargins.reset();
        m_effects.reset();
        m_appearance.reset();
        m_input.reset();
        m_menu.reset();
        const auto isCurrent = attachmentGuard();

        const auto winId = windowId();
        auto hWnd = reinterpret_cast<HWND>(winId);
        if (!Win32WindowProcHook::install(hWnd, this)) [[unlikely]] {
            if (isCurrent())
                cancelAttachment();
            return;
        }
        if (!isCurrent()) [[unlikely]]
            return;
        m_addedStyle = m_removedStyle = 0;
        m_frameMargins.applyBase();
        if (!isCurrent()) [[unlikely]]
            return;

        /*
         * WS_SYSMENU is removed, because the icons of the native system buttons otherwise appear if
         * Mica is enabled and the title bar is transparent.
         */
        const LONG_PTR style = ::GetWindowLongPtrW(hWnd, GWL_STYLE);
        const LONG_PTR chromeStyle = isSystemBorderEnabled()
                                         ? style & ~WS_SYSMENU
                                         : (style | WS_THICKFRAME | WS_CAPTION) & ~WS_SYSMENU;
        m_addedStyle = chromeStyle & ~style;
        m_removedStyle = style & ~chromeStyle;
        ::SetWindowLongPtrW(hWnd, GWL_STYLE, chromeStyle);
        if (!isCurrent()) [[unlikely]]
            return;

        // Without a frame change, the native title bar can appear during window recreation.
        changeFrame(hWnd, true);
        if (!isCurrent()) [[unlikely]]
            return;

        m_frameRestoration.scheduleRestoration(winId);
        Win32SystemMenu::updateTheme();
    }

    void Win32Backend::detached() {
        const auto hWnd = reinterpret_cast<HWND>(windowId());
        m_frameRestoration.recordPreviousFrame(hWnd);
        const bool restore = m_host->shouldRestoreNativeState() && ::IsWindow(hWnd);
        if (restore) {
            /*
             * The effects, the border color, the corners and the margins are reset while the hook
             * is installed, so that no state of the backend remains on a window that returns to the
             * frame of Qt.
             */
            const QPointer<Win32Backend> self(this);
            std::ignore = m_effects.setEffect(WindowChrome::NoEffect);
            if (!self) [[unlikely]]
                return;
            m_appearance.applyWindowCornerPreference(WindowChrome::DefaultCorners);
            if (!self) [[unlikely]]
                return;
            if (isSystemBorderEnabled() || m_appearance.outlineHidden())
                std::ignore = m_appearance.applyBorderColor({});
            std::ignore = m_dwm->extendFrameMargins({});
        }
        Win32WindowProcHook::uninstall(hWnd, this);
        m_frameRestoration.forgetIfReleased();
        if (restore && ::IsWindow(hWnd)) {
            // Style notifications can destroy the host. Remove the callback before restoration.
            const LONG_PTR style = ::GetWindowLongPtrW(hWnd, GWL_STYLE);
            ::SetWindowLongPtrW(hWnd, GWL_STYLE, (style & ~m_addedStyle) | m_removedStyle);
            if (::IsWindow(hWnd))
                changeFrame(hWnd, false);
        }
    }

    void Win32Backend::applySettings(const ChromeSettings &settings,
                                     ChromeSettings::Fields fields) {
        const auto isCurrent = attachmentGuard();
        if (fields & ChromeSettings::WindowCornerPreferenceField) {
            m_appearance.applyWindowCornerPreference(settings.windowCornerPreference());
            if (!isCurrent())
                return;
        }
        if (fields & ChromeSettings::EffectField) {
            std::ignore = m_effects.setEffect(settings.effect());
            if (!isCurrent())
                return;
            setActiveEffect(m_effects.activeEffect());
            if (!isCurrent())
                return;
        }
        // Only the system border receives the requested RGB color.
        if ((fields &
             (ChromeSettings::BorderColorField | ChromeSettings::InactiveBorderColorField)) &&
            isSystemBorderEnabled()) {
            const auto window = this->window();
            // An activeEffectChanged handler can change the color during replay.
            const QColor color = m_host->settings().borderColor(window && window->isActive());
            if (!m_appearance.applyBorderColor(color) && color.isValid()) {
                QWK_WARNING << "The border color is not available on this system";
            }
        }
    }

    bool Win32Backend::hasSystemBorder() const {
        return isSystemBorderEnabled();
    }

    bool Win32Backend::windowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam,
                                  LRESULT *result) {
        Q_ASSERT(hWnd);
        Q_ASSERT(result);

        *result = FALSE;

        /*
         * These messages are not handled, because handling them crashes. WM_QUIT is never posted to
         * a window procedure.
         */
        switch (message) {
            case WM_DESTROY:
            case WM_CLOSE:
            case WM_NCDESTROY:
            // Undocumented messages:
            case WM_UAHDESTROYWINDOW:
            case WM_UNREGISTER_WINDOW_SERVICES:
                return false;
            default:
                break;
        }

        if (!isValidWindow(hWnd)) {
            return false;
        }

        switch (message) {
            case WM_STYLECHANGING:
                if (static_cast<int>(wParam) == GWL_STYLE && lParam && m_host->backend() == this &&
                    m_host->buttons.isChangingStayOnTop()) {
                    /*
                     * QWindowsWindow rebuilds the style before adjusting the Z order. This used
                     * to restore WS_SYSMENU or remove the default caption of a bare Qt::Window.
                     * A change of the Z order must preserve the current frame in both directions.
                     */
                    auto style = reinterpret_cast<STYLESTRUCT *>(lParam);
                    constexpr DWORD mask =
                        WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
                    style->styleNew = (style->styleNew & ~mask) | (style->styleOld & mask);
                }
                break;
            case WM_WINDOWPOSCHANGING:
                m_frameRestoration.correctMove(hWnd, reinterpret_cast<WINDOWPOS *>(lParam));
                break;
            case WM_ACTIVATE: {
                // DWM keeps one border color, which the activation state selects.
                const ChromeSettings settings = m_host->settings();
                if (isSystemBorderEnabled() && settings.inactiveBorderColor().isValid()) {
                    std::ignore = m_appearance.applyBorderColor(
                        settings.borderColor(LOWORD(wParam) != WA_INACTIVE));
                }
                break;
            }
            default:
                if (isFrameColorChange(message)) {
                    const ManagedWindowGuard guard(this, hWnd);
                    m_appearance.reapplyDarkFrame();
                    if (!guard.isCurrent()) [[unlikely]]
                        return false;
                }
                break;
        }

        const auto current = attachmentGuard();
        const auto handle = [&](auto &handler) {
            return handler.handle(hWnd, message, wParam, lParam, result);
        };
        // Each handler can synchronously detach or destroy the backend.
        if (handle(m_input) || (current() && handle(m_frame)) ||
            (current() && m_host->settings().isSystemMenuEnabled() && handle(m_menu)))
            return true;
        if (!current()) [[unlikely]]
            return false;
        // Forwarding to the native event filters of the application
        if (!m_nativeDispatch.isEmpty()) {
            MSG msg = createMessageBlock(hWnd, message, wParam, lParam);
            qintptr res = 0;
            if (nativeDispatch(nativeEventType(), &msg, &res)) {
                *result = LRESULT(res);
                return true;
            }
        }
        return false; // Not handled
    }

    const BackendDescriptor win32BackendDescriptor = {
        "win32",
        [](const QString &platformName) {
            return platformName == u"windows"_s || platformName == u"direct2d"_s;
        },
        BackendDescriptor::construct<Win32Backend>,
        Win32WindowEffects::isSupported,
        [](WindowChrome::Feature feature) {
            switch (feature) {
                case WindowChrome::SystemMenu:
                    return true;
                case WindowChrome::BorderColor:
                    // DWM colors the system border, and the modules draw a border without it.
                    return Win32DwmApi::supportsFrameAttributes() || !isSystemBorderEnabled();
                case WindowChrome::WindowCornerPreference:
                    return Win32DwmApi::supportsFrameAttributes();
                default:
                    return false;
            }
        },
    };

}
