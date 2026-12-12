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

#include <QWKCore/windowchrome.h>

namespace QWK {

    class PlatformBackend;
    class Win32DwmApi;
    class Win32FrameMargins;

    /** @brief Available Windows APIs for window effects. */
    struct Win32EffectCapabilities final {
        bool systemBackdrop;
        bool legacyMica;
        bool legacyAcrylic;
        bool blur;

        [[nodiscard]] static Win32EffectCapabilities system();
        [[nodiscard]] bool supports(WindowChrome::Effect effect) const;
    };

    /**
     * @brief DWM effect of one window: Mica, Mica Alt, acrylic or the blur behind the window.
     *
     * At most one effect is active, because the effects share the backdrop and the frame margins
     * of the window. setEffect() disables the active effect before it enables the requested one,
     * and a failure to disable it retains its last confirmed value. A failure to enable the new
     * effect leaves no effect active. The effects reach DWM through the virtual functions of
     * Win32DwmApi.
     */
    class Win32WindowEffects final {
    public:
        explicit Win32WindowEffects(PlatformBackend *backend, Win32DwmApi &dwm,
                                    Win32FrameMargins &frameMargins);
        ~Win32WindowEffects();

        /** @brief Forgets the active effect, for a new native window. */
        void reset();

        /** @brief Returns the active effect. */
        [[nodiscard]] WindowChrome::Effect activeEffect() const {
            return m_active;
        }

        /**
         * @brief Replaces the active effect.
         *
         * @return @c true if @a effect is active afterwards. @c false if the system lacks the
         *         effect, if a native call fails, and if the backend detaches or attaches to
         *         another window during the call. A failure to disable the old effect also returns
         * @c false.
         */
        bool setEffect(WindowChrome::Effect effect);

        /** @brief Returns whether the running system supports an effect. */
        [[nodiscard]] static bool isSupported(WindowChrome::Effect effect);

    private:
        /** @brief Enables or disables one effect without changing the frame margins. */
        bool setEnabled(WindowChrome::Effect effect, bool enable,
                        Win32EffectCapabilities capabilities);

        /**
         * @brief Moves a Qt Quick window and back once after the first effect is enabled.
         *
         * The workaround was found by experiment, and the cause of the defect is unknown.
         */
        void applyQuickWorkaround();

        PlatformBackend *const m_backend;
        Win32DwmApi &m_dwm;
        Win32FrameMargins &m_frameMargins;
        WindowChrome::Effect m_active = WindowChrome::NoEffect;

        /** @brief Whether the move workaround of Qt Quick windows has run for the window. */
        bool m_quickWorkaroundApplied = false;

        Q_DISABLE_COPY_MOVE(Win32WindowEffects)
    };

}
