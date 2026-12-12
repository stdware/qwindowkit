/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32windoweffects_p.h"

#include <tuple>

#include "qwkglobal_p.h"
#include "platformbackend_p.h"
#include "win32dwmapi_p.h"
#include "win32framemargins_p.h"
#include "qwkwindowsextra_p.h"
#include "windowchrome_p.h"

namespace QWK {

    /*
     * The frame is extended from the left edge only, because negative margins on all edges can
     * expose the original title bar in the accent color. A left margin of 65536 covers the client
     * area without an extension from the top, in Qt Widgets and in Qt Quick.
     */
    static const QMargins kMaterialMargins(65536, 0, 0, 0);

    /** @brief Returns whether an effect is a material, which extends the frame into the window. */
    [[nodiscard]] static bool isMaterial(WindowChrome::Effect effect) {
        return effect == WindowChrome::Mica || effect == WindowChrome::MicaAlt ||
               effect == WindowChrome::Acrylic;
    }

    Win32WindowEffects::Win32WindowEffects(PlatformBackend *backend, Win32DwmApi &dwm,
                                           Win32FrameMargins &frameMargins)
        : m_backend(backend), m_dwm(dwm), m_frameMargins(frameMargins) {
    }

    Win32WindowEffects::~Win32WindowEffects() = default;

    void Win32WindowEffects::reset() {
        m_active = WindowChrome::NoEffect;
        m_quickWorkaroundApplied = false;
    }

    Win32EffectCapabilities Win32EffectCapabilities::system() {
        // The official backdrop attribute requires build 22621. Earlier builds use ACCENT_POLICY.
        const bool accent = DynamicApis::instance().pSetWindowCompositionAttribute != nullptr;
        const bool windows11 = Win32DwmApi::supportsFrameAttributes();
        return {windows11 && isWindowsBuildOrGreater(WindowsBuild::Win11_22H2), windows11,
                windows11 && accent, accent};
    }

    bool Win32EffectCapabilities::supports(WindowChrome::Effect effect) const {
        switch (effect) {
            case WindowChrome::NoEffect:
                return true;
            case WindowChrome::Blur:
                return blur;
            case WindowChrome::Acrylic:
                return systemBackdrop || legacyAcrylic;
            case WindowChrome::Mica:
                return systemBackdrop || legacyMica;
            case WindowChrome::MicaAlt:
                return systemBackdrop;
            default:
                return false;
        }
    }

    bool Win32WindowEffects::isSupported(WindowChrome::Effect effect) {
        return Win32EffectCapabilities::system().supports(effect);
    }

    bool Win32WindowEffects::setEnabled(WindowChrome::Effect effect, bool enable,
                                        Win32EffectCapabilities capabilities) {
        if (!capabilities.supports(effect))
            return !enable;
        const bool modern = capabilities.systemBackdrop;
        switch (effect) {
            case WindowChrome::Mica:
            case WindowChrome::MicaAlt: {
                if (!modern) {
                    /*
                     * Build 22000 uses the undocumented Mica attribute 1029 for enabling and
                     * disabling, and has no Mica Alt.
                     */
                    const BOOL value = enable;
                    return SUCCEEDED(
                        m_dwm.setWindowDwmAttribute(kDwmMicaEffect, &value, sizeof(value)));
                }
                const int backdrop = !enable                        ? kBackdropAuto
                                     : effect == WindowChrome::Mica ? kBackdropMainWindow
                                                                    : kBackdropTabbedWindow;
                return SUCCEEDED(m_dwm.setSystemBackdrop(backdrop));
            }

            case WindowChrome::Acrylic: {
                if (modern) {
                    return SUCCEEDED(
                        m_dwm.setSystemBackdrop(enable ? kBackdropTransientWindow : kBackdropAuto));
                }
                /*
                 * Windows 11 21H2 uses the private ACCENT_POLICY, which works before build 22621,
                 * unlike the official backdrop attribute. The gradient color is 0 in the #AABBGGRR
                 * format. The luminosity flags are retained deliberately, and the effect is not
                 * replaced by an ordinary blur.
                 */
                ACCENT_POLICY accent = {};
                accent.dwAccentState = enable ? kAccentAcrylicBlurBehind : kAccentDisabled;
                accent.dwAccentFlags = enable ? kAccentAcrylicWithLuminosity : kAccentNone;
                return m_dwm.setAccentPolicy(accent);
            }

            case WindowChrome::Blur:
                return m_dwm.setBlurBehind(enable);

            default:
                return !enable;
        }
    }

    void Win32WindowEffects::applyQuickWorkaround() {
        if (m_quickWorkaroundApplied || m_backend->host()->host()->isWidgetType())
            return;
        const auto hwnd = reinterpret_cast<HWND>(m_backend->windowId());
        /*
         * Each move delivers messages synchronously, whose handlers can destroy the backend or
         * replace the native window, and the remaining moves are then skipped.
         */
        const auto isCurrent = m_backend->attachmentGuard();
        RECT rect = {};
        if (!::GetWindowRect(hwnd, &rect) || ::IsRectEmpty(&rect))
            return;
        m_quickWorkaroundApplied = true;
        const POINT corners[] = {
            {rect.left,      rect.top       },
            {rect.right - 1, rect.bottom - 1}
        };
        bool complete = true;
        for (const auto &corner : corners) {
            complete = ::MoveWindow(hwnd, corner.x, corner.y, 1, 1, FALSE);
            if (!isCurrent()) [[unlikely]]
                return;
            if (!complete)
                break;
        }
        bool restored =
            ::MoveWindow(hwnd, rect.left, rect.top, RECT_WIDTH(rect), RECT_HEIGHT(rect), FALSE);
        if (!restored && isCurrent())
            restored = ::SetWindowPos(hwnd, nullptr, rect.left, rect.top, RECT_WIDTH(rect),
                                      RECT_HEIGHT(rect), SWP_NOZORDER | SWP_NOACTIVATE);
        if (isCurrent()) {
            m_quickWorkaroundApplied = complete && restored;
            if (!restored)
                QWK_WARNING << "Failed to restore the window geometry after applying the effect.";
        }
    }

    bool Win32WindowEffects::setEffect(WindowChrome::Effect effect) {
        // A previous cleanup can disable the backdrop and still fail to restore the margins.
        auto &margins = m_frameMargins;
        const bool pendingRestore =
            m_active == WindowChrome::NoEffect && margins.applied() == kMaterialMargins;
        if (effect == m_active && !pendingRestore)
            return true;

        /*
         * A synchronous Windows callback can destroy the backend or attach it to another window,
         * and the remaining steps then belong to the new state.
         */
        const auto isCurrent = m_backend->attachmentGuard();
        const auto restoreMargins = [this, &margins, &isCurrent] {
            const bool restored = margins.applyBase();
            if (!isCurrent()) [[unlikely]]
                return false;
            if (!restored)
                QWK_WARNING << "Failed to restore the frame margins after disabling the effect.";
            return restored;
        };

        const auto capabilities = m_dwm.effectCapabilities();
        // The active effect is disabled first, because the effects share the backdrop.
        if (m_active != WindowChrome::NoEffect) {
            const auto previous = m_active;
            m_active = WindowChrome::NoEffect;
            const bool disabled = setEnabled(previous, false, capabilities);
            if (!isCurrent()) [[unlikely]]
                return false;
            if (!disabled) {
                m_active = previous;
                QWK_WARNING << "Disabling the effect" << previous << "failed";
                return false;
            }
            if (!restoreMargins())
                return false;
        } else if (pendingRestore && !restoreMargins()) {
            return false;
        }
        if (effect == WindowChrome::NoEffect)
            return true;
        // Rejecting the request before cleanup previously retained a material until reattachment.
        if (!capabilities.supports(effect)) {
            QWK_WARNING << "The effect" << effect << "is not available on this system";
            return false;
        }

        /*
         * Neither the private Mica attribute nor ACCENT_POLICY can be read back. The margins are
         * changed first, and they are restored if the effect fails. An extended frame breaks the
         * blur behind the window for an unknown reason, therefore the blur keeps the base margins.
         */
        if (isMaterial(effect)) {
            const bool extended = margins.apply(kMaterialMargins);
            if (!isCurrent()) [[unlikely]]
                return false;
            if (!extended) {
                QWK_WARNING << "Failed to extend the frame margins for" << effect;
                return false;
            }
        }
        const bool enabled = setEnabled(effect, true, capabilities);
        if (!isCurrent()) [[unlikely]]
            return false;
        if (!enabled) {
            QWK_WARNING << "Failed to enable the effect" << effect;
            if (isCurrent())
                std::ignore = restoreMargins();
            return false;
        }
        m_active = effect;
        applyQuickWorkaround();
        return isCurrent();
    }

}
