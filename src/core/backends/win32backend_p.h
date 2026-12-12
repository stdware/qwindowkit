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

#include <QtGui/QColor>

#include <optional>

#include <QWKCore/qwkconfig.h>
#include <QWKCore/private/platformbackend_p.h>
#include <QWKCore/private/qwkwindows_p.h>
#include <QWKCore/private/win32frame_p.h>
#include <memory>
namespace QWK {
    /**
     * @brief Backend of the @c windows and @c direct2d platform plugins.
     *
     * The backend receives the messages of the native window through Win32WindowProcHook and
     * translates them into the behavior of the custom title bar: the hit test, the non-client area,
     * the system menu and the forwarding of the mouse messages of the system buttons.
     * Win32FrameMargins, Win32WindowEffects and Win32FrameRestoration hold the frame margins, the
     * DWM effects and the position of the frame across a recreation of the HWND. The virtual
     * functions of the DWM interface allow tests to replace the native calls.
     *
     * Qt implements @c Qt::ExpandedClientAreaHint on Windows with a separate title bar window,
     * fixed right-aligned buttons and a fixed hit test, which a custom title bar cannot use.
     * The backend therefore requires no window flags and keeps the native frame of Qt.
     */
    class QWK_CORE_EXPORT Win32Backend : public PlatformBackend, public Windows10Border {
        Q_OBJECT
        Q_INTERFACES(QWK::Windows10Border)
    public:
        explicit Win32Backend(BackendContext context,
                              std::unique_ptr<Win32DwmApi> dwm = std::make_unique<Win32DwmApi>());
        ~Win32Backend() override;

        void applySettings(const ChromeSettings &settings, ChromeSettings::Fields fields) override;
        [[nodiscard]] bool hasSystemBorder() const override;
        [[nodiscard]] qreal drawnBorderRadius() const override;
        void setDrawnBorderVisible(bool visible) override;
        void showSystemMenu(const QPoint &globalPos) override;

        /**
         * @brief Returns whether the border is needed, which is the case on Windows 10 if the
         *        system borders are enabled.
         */
        [[nodiscard]] bool isWindows10BorderNeeded() const override;
        [[nodiscard]] QColor windows10BorderColor() const override;
        void drawWindows10BorderNative() override;
        void setWindows10BorderActive(bool active) override;
        void setWindows10BorderPainted(bool painted) override;

    protected:
        void attached() override;
        void detached() override;

    public:
        bool windowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);

        Win32NonClientFrame &frame() {
            return m_frame;
        }

    private:
        void refreshBorderMargins();
        std::unique_ptr<Win32DwmApi> m_dwm;
        Win32FrameMargins m_frameMargins{this, *m_dwm};
        Win32WindowEffects m_effects{this, *m_dwm, m_frameMargins};
        Win32FrameRestoration m_frameRestoration{this};
        Win32FrameAppearance m_appearance = {this, *m_dwm};

    protected:
        Win32SystemMenu m_menu{this};
        Win32CaptionInput m_input = {this, m_menu};

    private:
        Win32NonClientFrame m_frame = {this, m_input};

        /*
         * Style bits that the attachment added and removed. The detachment reverts only these
         * bits, because Windows and Qt change other bits of the same style in between, such as
         * WS_VISIBLE, WS_DISABLED and WS_MAXIMIZE.
         */
        LONG_PTR m_addedStyle = 0;
        LONG_PTR m_removedStyle = 0;

        Q_DISABLE_COPY_MOVE(Win32Backend)
    };

}
