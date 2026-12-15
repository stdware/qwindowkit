/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

// Messages of the window procedure in the form of the native event filters of Qt.

#include <QtCore/QByteArray>

#include <QWKCore/private/qwkwindows_p.h>

// The header must not be included in headers other than the Windows helpers of shared/.

namespace QWK {

    /**
     * @brief Returns the current state of the mouse buttons and modifier keys as the @c MK_* flags
     *        of the @c wParam of a mouse message.
     *
     * The physical buttons are mapped to the logical buttons if the user has swapped them.
     */
    template <class KeyPressed>
    [[nodiscard]] constexpr WPARAM mouseKeyState(bool buttonSwapped, KeyPressed get) {
        WPARAM result = 0;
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

    /** @brief Client message and button transition for a non-client pointer event. */
    struct ClientMouseMessage final {
        UINT message = 0;
        WPARAM button = 0;
        bool pressed = false;
        bool xButton = false;
    };

    /** @brief Returns a zero message for events without a client mouse equivalent. */
    [[nodiscard]] inline constexpr ClientMouseMessage clientMouseMessage(UINT message) {
        switch (message) {
            case WM_NCPOINTERUPDATE:
            case WM_NCMOUSEMOVE:
                return {WM_MOUSEMOVE};
            case WM_NCMOUSEHOVER:
                return {WM_MOUSEHOVER};
            case WM_NCMOUSELEAVE:
                return {WM_MOUSELEAVE};
            case WM_NCPOINTERDOWN:
            case WM_NCLBUTTONDOWN:
                return {WM_LBUTTONDOWN, MK_LBUTTON, true};
            case WM_NCLBUTTONDBLCLK:
                return {WM_LBUTTONDBLCLK, MK_LBUTTON, true};
            case WM_NCPOINTERUP:
            case WM_NCLBUTTONUP:
                return {WM_LBUTTONUP, MK_LBUTTON, false};
            case WM_NCRBUTTONDOWN:
                return {WM_RBUTTONDOWN, MK_RBUTTON, true};
            case WM_NCRBUTTONDBLCLK:
                return {WM_RBUTTONDBLCLK, MK_RBUTTON, true};
            case WM_NCRBUTTONUP:
                return {WM_RBUTTONUP, MK_RBUTTON, false};
            case WM_NCMBUTTONDOWN:
                return {WM_MBUTTONDOWN, MK_MBUTTON, true};
            case WM_NCMBUTTONDBLCLK:
                return {WM_MBUTTONDBLCLK, MK_MBUTTON, true};
            case WM_NCMBUTTONUP:
                return {WM_MBUTTONUP, MK_MBUTTON, false};
            case WM_NCXBUTTONDOWN:
                return {WM_XBUTTONDOWN, 0, true, true};
            case WM_NCXBUTTONDBLCLK:
                return {WM_XBUTTONDBLCLK, 0, true, true};
            case WM_NCXBUTTONUP:
                return {WM_XBUTTONUP, 0, false, true};
            default:
                return {};
        }
    }

    [[nodiscard]] inline POINT messagePosition(LPARAM packed) {
        return {GET_X_LPARAM(packed), GET_Y_LPARAM(packed)};
    }

    [[nodiscard]] inline POINT clientPosition(HWND hwnd, LPARAM packed) {
        auto point = messagePosition(packed);
        ::ScreenToClient(hwnd, &point);
        return point;
    }

    // Returns the MSG structure that Qt builds for a message of the window procedure.
    [[nodiscard]] inline MSG createMessageBlock(HWND hWnd, UINT message, WPARAM wParam,
                                                LPARAM lParam) {
        Q_ASSERT(hWnd);

        MSG msg = {};
        msg.hwnd = hWnd;
        msg.message = message;
        msg.wParam = wParam;
        msg.lParam = lParam;

        const DWORD dwScreenPos = ::GetMessagePos();
        const bool nonClient = (message >= WM_NCCREATE && message <= WM_NCACTIVATE) ||
                               clientMouseMessage(message).message != 0;
        msg.pt = nonClient ? messagePosition(dwScreenPos) : clientPosition(hWnd, dwScreenPos);
        msg.time = ::GetMessageTime();
        return msg;
    }

    [[nodiscard]] inline QByteArray nativeEventType() {
        using namespace Qt::StringLiterals;
        return "windows_generic_MSG"_ba;
    }

}
