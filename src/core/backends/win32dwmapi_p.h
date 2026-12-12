/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QMargins>
#include <QtGui/QWindow>

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QWKCore/private/qwkwindows_p.h>
#include <QWKCore/private/win32windoweffects_p.h>
namespace QWK {
    struct ACCENT_POLICY;
    /** @brief DWM operations bound to the current native window. */
    class QWK_CORE_EXPORT Win32DwmApi {
    public:
        Win32DwmApi() = default;
        virtual ~Win32DwmApi();
        void bind(WId id) {
            m_window = id;
        }
        virtual bool extendFrameMargins(const QMargins &margins);
        /*
         * Minimal DWM interface, which allows regression tests of the backdrop capability and of
         * the failure paths.
         */
        [[nodiscard]] virtual Win32EffectCapabilities effectCapabilities() const;
        virtual HRESULT setSystemBackdrop(int type);
        virtual HRESULT setWindowDwmAttribute(DWORD attribute, const void *value, DWORD size);
        virtual bool setBlurBehind(bool enable);
        virtual bool setAccentPolicy(const ACCENT_POLICY &policy);
        /** @brief Returns whether DWM supports the border color and corner attributes. */
        [[nodiscard]] static bool supportsFrameAttributes();
        [[nodiscard]] virtual bool supportsBorderColor() const;
        [[nodiscard]] virtual bool supportsWindowCornerPreference() const;

    private:
        WId m_window = 0;
        Q_DISABLE_COPY_MOVE(Win32DwmApi)
    };
}
