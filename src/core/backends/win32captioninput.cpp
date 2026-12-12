/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32frame_p.h"

#include <QtGui/private/qhighdpiscaling_p.h>

#include <memory>
#include <optional>
#include <utility>

#include "qwkglobal_p.h"
#include "qwkwindowsextra_p.h"
#include "win32hittest_p.h"
#include "win32windowprochook_p.h"
#include "windowchrome_p.h"

namespace QWK {
    /**
     * @brief Returns the part of the window for a result of @c WM_NCHITTEST.
     *
     * @return ClientArea, TitleBar, ChromeButton, ResizeBorder or FixedBorder, or Outside for a
     *         result that is none of them.
     */
    [[nodiscard]] static inline constexpr WindowPart hitWindowPart(int hitTestResult) {
        switch (hitTestResult) {
            case HTCLIENT:
                return WindowPart::ClientArea;
            case HTCAPTION:
                return WindowPart::TitleBar;
            case HTSYSMENU:
            case HTHELP:
            case HTREDUCE:
            case HTZOOM:
            case HTCLOSE:
                return WindowPart::ChromeButton;
            case HTLEFT:
            case HTRIGHT:
            case HTTOP:
            case HTTOPLEFT:
            case HTTOPRIGHT:
            case HTBOTTOM:
            case HTBOTTOMLEFT:
            case HTBOTTOMRIGHT:
                return WindowPart::ResizeBorder;
            case HTBORDER:
                return WindowPart::FixedBorder;
            default:
                break;
        }
        return WindowPart::Outside;
    }

    Win32CaptionInput::~Win32CaptionInput() = default;
    void Win32CaptionInput::recordHit(int code) {
        lastHitTestResultRaw = code;
        lastHitTestResult = hitWindowPart(code);
    }
    std::optional<WindowChrome::Role> Win32CaptionInput::hitTestRoleAt(PlatformBackend *m_backend,
                                                                       QPoint nativePos) {
        const auto isCurrent = m_backend->attachmentGuard();
        const auto role = m_backend->host()->roleAt(
            QHighDpi::fromNativeLocalPosition(nativePos, m_backend->window()));
        if (!isCurrent()) [[unlikely]]
            return std::nullopt;
        if (role == WindowChrome::WindowIcon && m_backend->host()->buttons.hasButtonHandler(role))
            return WindowChrome::Interactive;
        return role;
    }

    /**
     * @brief Tag in the parameters of an emulated mouse message, which distinguishes the message
     *        from the messages of the system.
     */
    static constexpr WPARAM kMouseLeaveTag = MAKEWPARAM(44500, 61897);

    static void postMouseLeave(HWND hwnd) {
        ::PostMessageW(hwnd, WM_MOUSELEAVE, kMouseLeaveTag, 0);
    }

    /**
     * @brief Returns the current state of the mouse buttons and modifier keys as the @c MK_* flags
     *        of the @c wParam of a mouse message.
     *
     * The physical buttons are mapped to the logical buttons if the user has swapped them.
     */
    [[nodiscard]] static WPARAM currentKeyState() {
        WPARAM result = 0;
        const auto &get = [](const int virtualKey) -> bool {
            return (::GetAsyncKeyState(virtualKey) < 0);
        };
        const bool buttonSwapped = ::GetSystemMetrics(SM_SWAPBUTTON);
        if (get(VK_LBUTTON)) {
            result |= (buttonSwapped ? MK_RBUTTON : MK_LBUTTON);
        }
        if (get(VK_RBUTTON)) {
            result |= (buttonSwapped ? MK_LBUTTON : MK_RBUTTON);
        }
        if (get(VK_SHIFT)) {
            result |= MK_SHIFT;
        }
        if (get(VK_CONTROL)) {
            result |= MK_CONTROL;
        }
        if (get(VK_MBUTTON)) {
            result |= MK_MBUTTON;
        }
        if (get(VK_XBUTTON1)) {
            result |= MK_XBUTTON1;
        }
        if (get(VK_XBUTTON2)) {
            result |= MK_XBUTTON2;
        }
        return result;
    }

    /**
     * @brief Posts the client-area counterpart of a non-client mouse message to a window.
     *
     * A system button of the title bar is part of the client area for Qt, which receives no
     * non-client messages. The function converts the position to client coordinates and replaces
     * the hit-test code in @c wParam by the key state after the button transition of the message.
     */
    static void postClientMouseMessage(HWND hwnd, ClientMouseMessage event, WPARAM wParam,
                                       LPARAM lParam) {
        WPARAM keys = currentKeyState();
        const WORD xButton = event.xButton ? GET_XBUTTON_WPARAM(wParam) : 0;
        if (xButton == XBUTTON1)
            event.button = MK_XBUTTON1;
        else if (xButton == XBUTTON2)
            event.button = MK_XBUTTON2;
        // The queued transition specifies the state even if the physical state has changed.
        keys = event.pressed ? keys | event.button : keys & ~event.button;
        const auto pos = clientPosition(hwnd, lParam);
        ::PostMessageW(hwnd, event.message, MAKEWPARAM(keys, xButton), MAKELPARAM(pos.x, pos.y));
    }

    static void rearmMouseLeave(HWND hWnd, bool &blocked) {
        if (!std::exchange(blocked, false))
            return;
        Q_ASSERT(hWnd);
        TRACKMOUSEEVENT tme = {};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hWnd;
        tme.dwHoverTime = HOVER_DEFAULT;
        ::TrackMouseEvent(&tme);
    }

    bool Win32CaptionInput::handle(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam,
                                   LRESULT *result) {
        Q_ASSERT(hWnd);
        Q_ASSERT(result);
        switch (message) {
            case WM_MOUSELEAVE: {
                if (wParam != kMouseLeaveTag) {
                    /*
                     * Qt calls TrackMouseEvent() for every WM_MOUSEMOVE, which makes Windows send
                     * WM_MOUSELEAVE. The backend converts every WM_NCMOUSEMOVE over a system button
                     * into WM_MOUSEMOVE, so that Qt shows the hover state of the button, and
                     * Windows then sends many superfluous WM_MOUSELEAVE messages. Qt would treat
                     * them as the mouse leaving the control and clear the hover state, therefore
                     * they are filtered here.
                     */
                    const auto screenPoint = clientPosition(hWnd, ::GetMessagePos());
                    const auto role = hitTestRoleAt(m_backend, point2qpoint(screenPoint));
                    if (!role) [[unlikely]]
                        return false;
                    if (Win32HitTest::captionButton(*role) != HTNOWHERE) {
                        /*
                         * Whether the last WM_MOUSELEAVE was filtered is recorded, because Qt calls
                         * TrackMouseEvent() again only after it has received WM_MOUSELEAVE. Without
                         * the record, the client area stops responding to mouse input.
                         */
                        mouseLeaveBlocked = true;
                        *result = FALSE;
                        return true;
                    }
                }
                mouseLeaveBlocked = false;
                break;
            }

            case WM_MOUSEMOVE: {
                /*
                 * When the mouse is outside the system buttons, the backend calls TrackMouseEvent()
                 * on behalf of Qt and clears mouseLeaveBlocked, as if Qt had received the filtered
                 * WM_MOUSELEAVE.
                 */
                if (lastHitTestResult != WindowPart::ChromeButton)
                    rearmMouseLeave(hWnd, mouseLeaveBlocked);
                break;
            }

            case WM_NCMOUSELEAVE: {
                const WindowPart currentWindowPart = lastHitTestResult;
                if (currentWindowPart == WindowPart::ChromeButton) {
                    /*
                     * After a press on a system button and a mouse movement, Windows treats the
                     * pressed area as HTCLIENT, presumably because of the forwarded
                     * WM_NCLBUTTONDOWN. A WM_NCMOUSELEAVE then arrives immediately, followed by
                     * many WM_MOUSEMOVE messages. Qt received no leave if the backend filtered
                     * WM_MOUSELEAVE, so Qt does not rearm client tracking. Request the next leave
                     * even if no further client move occurs.
                     */
                    rearmMouseLeave(hWnd, mouseLeaveBlocked);
                } else {
                    if (mouseLeaveBlocked) {
                        /*
                         * The mouse moves from a system button to another part of the non-client
                         * area. An emulated WM_MOUSELEAVE resets the state of the button.
                         */
                        postMouseLeave(hWnd);
                    }

                    if (currentWindowPart == WindowPart::Outside) {
                        /*
                         * The cached window part is not cleared when the mouse leaves the window
                         * from the client area. If the mouse then enters through the non-client
                         * area, the cached part is still HTCLIENT, which has no adverse effect.
                         *
                         * A pending client press may outlive the last non-client move. Release
                         * the implicit grab of the host even if no further move arrives.
                         */
                        m_backend->host()->releaseMouseGrab();
                    }
                }
                break;
            }

            default: {
                const auto client = clientMouseMessage(message);
                if (!client.message)
                    return false;
                if (message == WM_NCMOUSEMOVE) {
                    if (lastHitTestResult != WindowPart::ChromeButton) {
                        /*
                         * https://github.com/qt/qtbase/blob/e26a87f1ecc40bc8c6aa5b889fce67410a57a702/src/widgets/kernel/qwidgetwindow.cpp#L472
                         * At a mouse press, QWidgetWindow implicitly grabs the topmost widget under
                         * the mouse and sets qt_button_down to the widget. No other widget accepts
                         * mouse events until QWidgetWindow receives the mouse release and resets
                         * qt_button_down to null.
                         */

                        /*
                         * A click outside an open pop-up menu closes the menu. If the click is on
                         * the draggable area of the title bar, the other widgets stop accepting
                         * mouse input afterwards.
                         */

                        // Two cases exist if the mouse is in the draggable area of the title bar.

                        /*
                         * 1. If the main window has the focus and the last result of WM_NCHITTEST
                         * is HTCAPTION, Windows handles the click in the title bar, and Qt does not
                         * receive it.
                         */

                        /*
                         * 2. If the main window has an open pop-up menu, a press on the title bar
                         * makes Windows send WM_LBUTTONDOWN to the window of the pop-up menu, which
                         * closes the menu. Qt forwards the event to the QWidget under the mouse,
                         * and the processing by QWidgetWindow grabs the title bar widget
                         * implicitly. After the menu closes, Windows sends WM_NCHITTEST at once,
                         * and the result is HTCAPTION, because the mouse is in the draggable area.
                         * The release therefore arrives as WM_NCLBUTTONUP, a non-client message
                         * that Qt ignores. QWidgetWindow receives no release in the client area,
                         * the grab remains, and other widgets receive no mouse events.
                         */

                        /*
                         * The backend does not observe the menu window and cannot capture the mouse
                         * press, therefore the press cannot be recorded. The main window receives
                         * WM_NCMOUSEMOVE immediately after the menu closes, and the backend then
                         * posts a mouse release and clears qt_button_down. When WM_NCMOUSEMOVE
                         * arrives, no control can legitimately hold the grab.
                         */

                        /*
                         * A window with the native title bar does not have the problem.
                         * QWidgetWindow also handles the forwarded press when the menu closes, but
                         * the native title bar is not a QWidget, therefore no widget is grabbed,
                         * and qt_button_down remains null.
                         */

                        m_backend->host()->releaseMouseGrab();

                        /*
                         * If the mouse moves from a system button to another part of the non-client
                         * area, a WM_MOUSELEAVE is sent.
                         */
                        if (mouseLeaveBlocked) {
                            postMouseLeave(hWnd);
                        }
                    }
                }

                if (lastHitTestResult == WindowPart::ChromeButton) {
                    const ManagedWindowGuard guard(m_backend, hWnd);
                    if (message == WM_NCMOUSEMOVE) {
                        /*
                         * DefWindowProc() is called for WM_NCMOUSEMOVE over a system button, and
                         * the call can process messages in a nested loop. A synthetic hover on
                         * Windows 11 also opened Snap Layout without the call. Physical input
                         * and other Windows versions remain unverified.
                         */
                        *result = ::DefWindowProcW(hWnd, WM_NCMOUSEMOVE, wParam, lParam);
                        if (!guard.isCurrent()) [[unlikely]]
                            return true;
                        postClientMouseMessage(hWnd, client, wParam, lParam);
                        return true;
                    }

                    if (lastHitTestResultRaw == HTSYSMENU) {
                        if (message == WM_NCLBUTTONDOWN) {
                            m_menu.iconPress(hWnd, message, wParam, lParam, result);
                            return true;
                        }
                        if (message == WM_NCLBUTTONDBLCLK) {
                            // Windows sends WM_SYSCOMMAND with SC_CLOSE.
                            *result = ::DefWindowProcW(hWnd, message, wParam, lParam);
                            return true;
                        }
                    }
                    // Only handled X button messages outside the system icon return TRUE.
                    *result = client.xButton && lastHitTestResultRaw != HTSYSMENU ? TRUE : FALSE;
                    postClientMouseMessage(hWnd, client, wParam, lParam);
                    return true;
                }
                break;
            }
        }
        return false;
    }

}
