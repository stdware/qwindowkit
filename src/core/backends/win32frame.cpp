/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32frame_p.h"

#include <QtCore/QScopeGuard>

#include <QtGui/private/qhighdpiscaling_p.h>

#include <memory>
#include <optional>
#include <utility>

#include "qwkglobal_p.h"
#include "qwkwindowsextra_p.h"
#include "win32hittest_p.h"
#include "windowchrome_p.h"

#include <shellapi.h>

#ifndef ABM_GETAUTOHIDEBAREX
#  define ABM_GETAUTOHIDEBAREX 0x0000000b
#endif

namespace QWK {
    Win32FrameAppearance::~Win32FrameAppearance() = default;
    Win32NonClientFrame::~Win32NonClientFrame() = default;
    /** @brief Colors of the top border that Windows 10 draws for a window with a frame. */
    [[maybe_unused]] static constexpr const struct {
        const uint32_t activeLight = MAKE_RGBA_COLOR(110, 110, 110, 255);   // #6E6E6E
        const uint32_t activeDark = MAKE_RGBA_COLOR(51, 51, 51, 255);       // #333333
        const uint32_t inactiveLight = MAKE_RGBA_COLOR(167, 167, 167, 255); // #A7A7A7
        const uint32_t inactiveDark = MAKE_RGBA_COLOR(61, 61, 62, 255);     // #3D3D3E
    } kWindowsColorSet;

    QColor Win32FrameAppearance::windows10BorderColor() const {
        const auto window = m_backend->window();
        if (!m_backend->windowId() || !window)
            return {};
        const auto hwnd = reinterpret_cast<HWND>(m_backend->windowId());
        const bool dark = isDarkThemeActive() && isDarkWindowFrameEnabled(hwnd);
        if (window->isActive()) {
            return isWindowFrameBorderColorized()
                       ? accentColor()
                       : QColor(dark ? kWindowsColorSet.activeDark : kWindowsColorSet.activeLight);
        }
        return QColor(dark ? kWindowsColorSet.inactiveDark : kWindowsColorSet.inactiveLight);
    }

    void Win32FrameAppearance::drawWindows10BorderNative() {
        if (!m_backend->windowId())
            return;

        /*
         * https://github.com/microsoft/terminal/blob/71a6f26e6ece656084e87de1a528c4a8072eeabd/src/cascadia/WindowsTerminal/NonClientIslandWindow.cpp#L1025
         * https://docs.microsoft.com/en-us/windows/win32/dwm/customframe#extending-the-client-frame
         *
         * A black rectangle makes DWM show the native top border.
         */
        QWK::drawWindows10BorderNative(reinterpret_cast<HWND>(m_backend->windowId()));
    }

    qreal Win32FrameAppearance::drawnBorderRadius() const {
        if (!m_backend->windowId() || !m_backend->window() ||
            !m_dwm.supportsWindowCornerPreference() ||
            m_appliedCorners == WindowChrome::SquareCorners)
            return 0;
        const auto hwnd = reinterpret_cast<HWND>(m_backend->windowId());
        const auto isArranged = DynamicApis::instance().pIsWindowArranged;
        if (isArranged && isArranged(hwnd))
            return 0;
        // DWM scales the Windows 11 radii with the monitor DPI, independently of Qt scaling.
        const int radius = m_appliedCorners == WindowChrome::SmallRoundedCorners ? 4 : 8;
        return radius * dpiForWindow(hwnd) / (96.0 * m_backend->window()->devicePixelRatio());
    }

    void Win32FrameAppearance::setDrawnBorderVisible(bool visible) {
        if (isSystemBorderEnabled() || visible == m_outlineHidden || !m_backend->windowId() ||
            !m_dwm.supportsBorderColor())
            return;
        /*
         * The DWM outline covers the outer pixels of the client area even without system
         * borders. DWMWA_COLOR_NONE removes it. DWMWA_COLOR_DEFAULT restores it.
         */
        const COLORREF color = visible ? 0xFFFFFFFEu : 0xFFFFFFFFu;
        const auto isCurrent = m_backend->attachmentGuard();
        const auto result = m_dwm.setWindowDwmAttribute(kDwmBorderColor, &color, sizeof(color));
        if (!isCurrent())
            return;
        if (SUCCEEDED(result))
            m_outlineHidden = visible;
        else
            QWK_WARNING << "Failed to change the DWM border visibility" << result;
    }

    void Win32FrameAppearance::applyWindowCornerPreference(
        WindowChrome::CornerPreference preference) {
        /*
         * DWMWA_WINDOW_CORNER_PREFERENCE is a set-only attribute. Leave the native setting
         * untouched until an explicit override, and reset only an override of this HWND.
         * The values of CornerPreference match DWM_WINDOW_CORNER_PREFERENCE.
         */
        const bool overrideCorners = preference != WindowChrome::DefaultCorners;
        if ((!overrideCorners && m_appliedCorners == WindowChrome::DefaultCorners) ||
            !m_backend->windowId() || !m_dwm.supportsWindowCornerPreference())
            return;
        const auto isCurrent = m_backend->attachmentGuard();
        const HRESULT result =
            m_dwm.setWindowDwmAttribute(kDwmCornerPreference, &preference, sizeof(preference));
        if (!isCurrent())
            return;
        if (FAILED(result)) {
            QWK_WARNING << "Failed to set the window corner preference" << preference << result;
            return;
        }
        m_appliedCorners = preference;
    }

    bool Win32FrameAppearance::applyBorderColor(const QColor &color) {
        if (!m_dwm.supportsBorderColor() || !m_backend->windowId())
            return false;
        // DWMWA_COLOR_DEFAULT restores the border color of the system.
        const COLORREF colorRef =
            color.isValid() ? RGB(color.red(), color.green(), color.blue()) : 0xFFFFFFFF;
        return SUCCEEDED(m_dwm.setWindowDwmAttribute(kDwmBorderColor, &colorRef, sizeof(colorRef)));
    }

    void Win32FrameAppearance::reapplyDarkFrame() {
        const auto hWnd = reinterpret_cast<HWND>(m_backend->windowId());
        if (!hWnd)
            return;
        /*
         * The attribute keeps the value that Qt has set, which depends on the color scheme, the
         * palette and the flags of the window. Only an enabled dark frame is written again, and
         * a failed query writes nothing.
         */
        if (!isDarkWindowFrameEnabled(hWnd))
            return;
        const BOOL enable = TRUE;
        const auto attr = darkFrameAttribute();
        std::ignore = m_dwm.setWindowDwmAttribute(attr, &enable, sizeof(enable));
    }

    // The thickness of an auto-hide taskbar in pixels.
    static constexpr const quint8 kAutoHideTaskBarThickness = 2;

    bool Win32NonClientFrame::handle(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam,
                                     LRESULT *result) {
        Q_ASSERT(hWnd);
        Q_ASSERT(result);
        switch (message) {
            case WM_NCHITTEST: {
                /*
                 * A Win32 window with WS_THICKFRAME is resized outside its visible area. The style
                 * adds three transparent resize areas beside the left, right and bottom edges, 8
                 * pixels wide at 100 percent scaling, which DWM draws and controls. They belong to
                 * the window area but not to the client area, and therefore to the non-client area.
                 *
                 * If WM_NCCALCSIZE turned the whole window area into client area, the resize areas
                 * would become part of the client area and visible, and resizing would appear to
                 * happen inside the window. Making them transparent again would break the frame
                 * shadow of DWM. Embedding the window into a larger transparent window with a
                 * custom shadow would avoid this, but the embedding complicates the code and the
                 * window structure. Removing only the top area of the window avoids it as well.
                 * Removing the top area, however, also removes the top border, which can
                 * only be restored with painting in WM_PAINT as Windows Terminal does. Such
                 * painting breaks the backing store of Qt and cannot be done from a native event
                 * filter either. The four borders would also become white, which is unsuitable for
                 * the dark mode, and the 8 pixel borders of Windows 7 would look worse than the 1
                 * pixel borders of Windows 10.
                 *
                 * QWindowKit therefore keeps the left, right and bottom edges of the native frame
                 * and removes the whole top part. The window keeps the appearance and the behavior
                 * of a native Win32 window without a title bar, and resizing causes no flicker or
                 * jitter. The top border is painted by QWindowKit, and a suitable color makes it
                 * indistinguishable from the border of the system.
                 */
                const auto local = clientPosition(hWnd, lParam);
                RECT client = {};
                if (!::GetClientRect(hWnd, &client))
                    return false;
                const auto point = point2qpoint(local);
                const auto role = Win32CaptionInput::hitTestRoleAt(m_backend, point);
                if (!role)
                    return false;
                const Win32HitTest hit = {point, QSize(RECT_WIDTH(client), RECT_HEIGHT(client)),
                                          m_backend->host()->isHostWidthFixed(),
                                          m_backend->host()->isHostHeightFixed()};
                const int button = Win32HitTest::captionButton(*role);
                if (button != HTNOWHERE) {
                    *result = hit.buttonHit(button, isWindowNoState(hWnd));
                } else {
                    const int frame = resizeBorderThickness(hWnd);
                    Qt::WindowStates states;
                    states.setFlag(Qt::WindowMaximized, isMaximized(hWnd));
                    states.setFlag(Qt::WindowFullScreen, isFullScreen(hWnd));
                    const bool system = isSystemBorderEnabled();
                    const auto isCurrent = m_backend->attachmentGuard();
                    const int original =
                        system ? int(::DefWindowProcW(hWnd, WM_NCHITTEST, 0, lParam)) : HTCLIENT;
                    if (!isCurrent())
                        return false;
                    *result = original == HTCLIENT ? hit.clientHit(*role, frame, system, states)
                                                   : hit.nativeFrameHit(original);
                }
                m_input.recordHit(int(*result));
                return true;
            }

            case WM_WINDOWPOSCHANGING: {
                /*
                 * Toggling the setting "Show accent color on title bars and window borders" or
                 * calling DrawMenuBar() makes Windows send WM_WINDOWPOSCHANGING with the flags
                 * 0x37. Without intervention, the whole client area shifts to the left until the
                 * next repaint. SWP_NOCOPYBITS prevents the shift. The cause of the shift and the
                 * reason why the flag prevents it are unknown.
                 */
                static constexpr const auto kBadWindowPosFlag =
                    SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED;
                const auto windowPos = reinterpret_cast<LPWINDOWPOS>(lParam);
                if (windowPos && windowPos->flags == kBadWindowPosFlag) {
                    windowPos->flags |= SWP_NOCOPYBITS;
                }
                break;
            }

            case WM_SHOWWINDOW: {
                if (!wParam || !isWindowNoState(hWnd)) {
                    break;
                }
                /*
                 * A window that D3D paints, such as a Qt Quick window, shows a white line at the
                 * top when it is shown for the first time, presumably a remainder of the original
                 * frame. The line disappears after a resize, therefore the window is enlarged by 1
                 * pixel and restored immediately, which the user does not see. The workaround has
                 * no documented basis and can stop working with a later version of Windows.
                 */
                RECT windowRect = {};
                if (!::GetWindowRect(hWnd, &windowRect) || ::IsRectEmpty(&windowRect))
                    break;
                static constexpr const auto swpFlags = SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE |
                                                       SWP_FRAMECHANGED | SWP_NOOWNERZORDER;
                // The resize sends messages to Qt, whose handlers can destroy the backend.
                const auto isCurrent = m_backend->attachmentGuard();
                if (!::SetWindowPos(hWnd, nullptr, 0, 0, RECT_WIDTH(windowRect) + 1,
                                    RECT_HEIGHT(windowRect) + 1, swpFlags) ||
                    !isCurrent()) [[unlikely]]
                    return false;
                if (!::SetWindowPos(hWnd, nullptr, 0, 0, RECT_WIDTH(windowRect),
                                    RECT_HEIGHT(windowRect), swpFlags) ||
                    !isCurrent()) [[unlikely]]
                    return false;
                break;
            }

            default:
                break;
        }

        if (!isSystemBorderEnabled()) {
            switch (message) {
                case WM_NCUAHDRAWCAPTION:
                case WM_NCUAHDRAWFRAME: {
                    /*
                     * The undocumented messages draw the themed window borders. Blocking them
                     * prevents the borders from being drawn over the client area.
                     */
                    *result = FALSE;
                    return true;
                }
                /*
                 * WM_NCPAINT is not blocked, because the frame shadow lies in the non-client area
                 * and DWM composition is always enabled since Windows 8.
                 */
                case WM_NCACTIVATE: {
                    /*
                     * DefWindowProc() does not repaint the window border if lParam, normally an
                     * HRGN, is -1, as the section about lParam documents:
                     *
                     * https://docs.microsoft.com/en-us/windows/win32/winmsg/wm-ncactivate
                     *
                     * Setting the result to 0 instead would make the window ignore the change of
                     * its activation state.
                     */
                    *result = ::DefWindowProcW(hWnd, WM_NCACTIVATE, wParam, -1);
                    return true;
                }
                case WM_SETICON:
                case WM_SETTEXT: {
                    /*
                     * The native caption painting is suppressed without hiding the window, because
                     * toggling WS_VISIBLE and forcing frame changes interrupts DirectComposition,
                     * which makes transparent Qt Quick windows blink.
                     */
                    const auto oldStyle = static_cast<DWORD>(::GetWindowLongPtrW(hWnd, GWL_STYLE));
                    /*
                     * DefWindowProc() reads the caption style when it repaints the text and the
                     * icons. The style is restored without a recalculation of the frame, so that
                     * the client geometry, the shadow and the native hit test remain unchanged.
                     */
                    const DWORD newStyle = (oldStyle & ~WS_CAPTION);
                    ::SetWindowLongPtrW(hWnd, GWL_STYLE, static_cast<LONG_PTR>(newStyle));
                    const auto restoreStyle = qScopeGuard([hWnd, oldStyle]() {
                        ::SetWindowLongPtrW(hWnd, GWL_STYLE, static_cast<LONG_PTR>(oldStyle));
                    });
                    const LRESULT originalResult = ::DefWindowProcW(hWnd, message, wParam, lParam);
                    *result = originalResult;
                    return true;
                }
                default:
                    break;
            }
        }
        return false;
    }

    bool Win32NonClientFrame::calculateSize(HWND hWnd, [[maybe_unused]] UINT message, WPARAM wParam,
                                            LPARAM lParam, LRESULT *result) {
        Q_ASSERT(hWnd);
        Q_ASSERT(result);

        /*
         * WM_NCCALCSIZE is sent when the size and the position of the client area of a window must
         * be calculated, which lets an application control the client area when the size or the
         * position of the window changes. If wParam is TRUE, lParam points to an NCCALCSIZE_PARAMS
         * structure with the information for calculating the new client rectangle. If wParam is
         * FALSE, lParam points to a RECT that holds the proposed window rectangle on entry and must
         * hold the client area in screen coordinates on return.
         *
         * The non-client area is the part that the system provides, such as the title bar, the
         * borders, the frame shadow, the menu bar and the scroll bars, while Qt paints most of the
         * window itself. The non-client area cannot be removed, but it disappears if the client
         * area covers it, which happens if lParam is left unchanged. Modifying lParam makes the
         * non-client area and the borders visible again. The top margin behaves differently: DWM
         * draws the whole title bar for every top margin unless the top margin is left unchanged
         * and the whole top area, the title bar and the 1 pixel border, is removed. The source code
         * of Windows Terminal confirms this. Keeping all four borders is therefore complicated.
         */

        /*
         * If wParam is FALSE, lParam points to a RECT with the proposed window rectangle. The
         * handler changes the RECT to the new client area, and the return value must be 0.
         *
         * If wParam is TRUE, lParam points to an NCCALCSIZE_PARAMS structure. Its first RECT has
         * the meaning of the RECT of the FALSE case. The other two RECTs and the return value can
         * mark the parts of the source and destination rectangles that are valid and preserved. The
         * handler does not preserve parts of the client area selectively and returns 0, which
         * preserves the whole former client area aligned with the upper left corner of the new
         * client area.
         */

        const auto clientRect = wParam ? &(reinterpret_cast<LPNCCALCSIZE_PARAMS>(lParam))->rgrc[0]
                                       : reinterpret_cast<LPRECT>(lParam);
        /*
         * Workaround for the flicker during resizing of a window that D3D or Vulkan paints. OpenGL
         * does not flicker and is excluded. In measurements on 60, 120, 144 and 240 Hz monitors
         * with V-Sync of Qt Quick disabled, the flicker disappeared at 60 Hz and below and was
         * greatly reduced above 60 Hz.
         *
         * The workaround is effective only if the application disables V-Sync.
         */
        [[maybe_unused]] const auto &flickerReducer =
            qScopeGuard([window = QPointer<QWindow>(m_backend->window())]() {
                // QWK_DISABLE_FLICKER_WORKAROUND disables the workaround.
                static const bool disableThis =
                    qEnvironmentVariableIntValue("QWK_DISABLE_FLICKER_WORKAROUND");
                if (disableThis) {
                    return;
                }
                /*
                 * When the message arrives, the size of the window has already changed, and the
                 * message precedes the notifications of the client size, WM_WINDOWPOSCHANGED and
                 * WM_SIZE. D3D and Vulkan paint immediately, so that the user sees the new size as
                 * early as possible.
                 */
                /*
                 * QSurface::RasterGLSurface is deprecated since Qt 6.11, and the project removes
                 * the API deprecated up to the newest Qt version. The comparison therefore applies
                 * only to the Qt versions before 6.11, which declare the enumerator without
                 * deprecation.
                 */
                const auto &isTargetSurface = [](const QSurface::SurfaceType st) {
                    return st != QSurface::RasterSurface && st != QSurface::OpenGLSurface &&
#if QT_VERSION < QT_VERSION_CHECK(6, 11, 0)
                           st != QSurface::RasterGLSurface &&
#endif
                           st != QSurface::OpenVGSurface;
                };

                if (window && isTargetSurface(window->surfaceType()) &&
                    DynamicApis::instance().pDwmFlush) {
                    DynamicApis::instance().pDwmFlush();
                }
            });

        bool max = isMaximized(hWnd);
        bool full = isFullScreen(hWnd);

        if (isSystemBorderEnabled()) {
            /*
             * The original top margin is stored before the default window procedure applies the
             * default frame.
             */
            const LONG originalTop = clientRect->top;
            /*
             * The default frame is applied, because the left, bottom and right edges keep the
             * standard frame, the resize border and the frame shadow. Returning 0 here would remove
             * the whole frame including the resize border and the shadow, which is how most
             * applications customize their title bars on Windows. That approach works, but it keeps
             * less of the native frame.
             */
            const LRESULT originalResult = ::DefWindowProcW(hWnd, WM_NCCALCSIZE, wParam, lParam);
            if (originalResult != 0) {
                *result = originalResult;
                return true;
            }

            /*
             * The top from before the default frame is applied again, which removes the whole top
             * frame, the title bar and the top border. The top frame can only be removed entirely
             * or left unchanged. Modifying the top margin cannot keep the top border, because DWM
             * then draws the original title bar for every margin. The top frame is therefore
             * removed, and the top border is restored separately.
             */
            clientRect->top = originalTop;

            /*
             * On Windows 11, DWM draws a visible frame border at the top of every window with
             * WS_THICKFRAME, typically 1 physical pixel as reported by
             * DWMWA_VISIBLE_FRAME_BORDER_THICKNESS. The border covers the top of the client area,
             * therefore the client rectangle is shifted by its thickness while the window is
             * neither maximized nor full screen.
             */
            if (isWindowsBuildOrGreater(WindowsBuild::Win11) && !max && !full) {
                int size = windowFrameBorderThickness(hWnd);

                clientRect->top += size;
                clientRect->bottom += size;
            }
        }

        /*
         * A full screen window has the size of WS_POPUP and no borders, and the default frame needs
         * no correction.
         */
        if (max && !full) {
            /*
             * A maximized window is slightly larger than the work area of the monitor. Windows
             * positions the resize handles outside the monitor and clips the window to the monitor,
             * because a maximized window cannot be resized.
             */
            const LONG frameSize = resizeBorderThickness(hWnd);
            clientRect->top += frameSize;
            if (!isSystemBorderEnabled()) {
                clientRect->bottom -= frameSize;
                clientRect->left += frameSize;
                clientRect->right -= frameSize;
            }
        }
        /*
         * If the monitor has an auto-hide taskbar, the window is reduced slightly on the edge of
         * the taskbar, so that the mouse can still reveal the taskbar. MONITOR_DEFAULTTONEAREST
         * finds the monitor also while the window is restored from the minimized state.
         */
        if (max || full) {
            APPBARDATA abd = {};
            abd.cbSize = sizeof(abd);
            const UINT taskbarState = ::SHAppBarMessage(ABM_GETSTATE, &abd);
            // Checks whether an auto-hide taskbar exists at all.
            if (taskbarState & ABS_AUTOHIDE) {
                const RECT monitorRect = monitorForWindow(hWnd).rcMonitor;
                // Returns whether the monitor of the window has an auto-hide taskbar on an edge.
                const auto hasAutohideTaskbar = [monitorRect](const UINT edge) -> bool {
                    APPBARDATA abd2 = {};
                    abd2.cbSize = sizeof(abd2);
                    abd2.uEdge = edge;
                    abd2.rc = monitorRect;
                    const auto hTaskbar =
                        reinterpret_cast<HWND>(::SHAppBarMessage(ABM_GETAUTOHIDEBAREX, &abd2));
                    return (hTaskbar != nullptr);
                };
                const bool top = hasAutohideTaskbar(ABE_TOP);
                const bool bottom = hasAutohideTaskbar(ABE_BOTTOM);
                const bool left = hasAutohideTaskbar(ABE_LEFT);
                const bool right = hasAutohideTaskbar(ABE_RIGHT);
                /*
                 * The window is reduced slightly on every edge with a taskbar. The reduction does
                 * not reveal the taskbar from a full screen window on the primary display, which
                 * matches Edge, Firefox, Chrome, Sublime Text and PowerPoint, none of which reveals
                 * the taskbar from full screen mode. The reduction works for maximized windows.
                 */
                if (top) {
                    clientRect->top += kAutoHideTaskBarThickness;
                } else if (bottom) {
                    clientRect->bottom -= kAutoHideTaskBarThickness;
                } else if (left) {
                    clientRect->left += kAutoHideTaskBarThickness;
                } else if (right) {
                    clientRect->right -= kAutoHideTaskBarThickness;
                }
            }
        }
        /*
         * WVR_REDRAW reduces the visual artifacts of resizing. The return value must be 0 if wParam
         * is FALSE, as the documentation of Microsoft specifies. A window that D3D paints must not
         * return WVR_REDRAW, because Windows then misplaces the client pixels and the child windows
         * by the width and the height of the upper left non-client area. The defect is confirmed
         * from Windows 7 to Windows 10 and is untested on Windows 11 and on earlier systems.
         */

        /*
         * https://github.com/chromium/chromium/blob/5d297da3cf2a642e9ace2b23fed097370bc70814/ui/views/win/hwnd_message_handler.cc#L2330
         * Chromium does not return WVR_REDRAW, because child HWNDs are otherwise mispositioned.
         */
        *result = FALSE;
        return true;
    }

}
