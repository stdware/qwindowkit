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

#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtGui/QWindow>

#include <QWKCore/private/sharedeventfilter_p.h>

namespace QWK {

    class PlatformBackend;

    /**
     * @brief Behavior of the caption and of the resize border, implemented with Qt events.
     *
     * The Qt backend, the Linux backends and the Cocoa backend install the filter on their shared
     * event dispatcher. The filter tracks the left mouse button independently of the system menu.
     * - Idle: no gesture is active.
     * - WaitingRelease: a left press that the filter does not consume. The application receives the
     *   gesture, and the filter waits for the release.
     * - PreparingMove: a left press on the caption. The system move starts at the first movement,
     *   because a system move started at the press suppresses the release of a click.
     * - Moving: the system move, or its emulation, is running. The filter consumes the events of
     *   the gesture until the release.
     * - Resizing: a left press on the resize border has started a system resize. The filter
     *   consumes the events of the gesture until the release.
     *
     * A right press on the caption opens the system menu of the backend if the system menu is
     * enabled and supported. A double click on the caption toggles the maximized state under the
     * conditions of ChromeButtonActions::toggleMaximized() if the window is resizable. A press on
     * the resize border resizes the window even on the caption. AppKit provides the resize border
     * and cursors on the Cocoa platform plugin.
     */
    class CaptionInputFilter final : public QObject, public SharedEventFilter {
        Q_OBJECT
    public:
        /** @brief Installs caption input on the backend, which outlives the filter. */
        explicit CaptionInputFilter(PlatformBackend *backend);
        ~CaptionInputFilter() override;

        /** @brief Thickness of the emulated resize border in device-independent pixels. */
        static constexpr int resizeBorderThickness = 8;

    protected:
        bool sharedEventFilter(QObject *object, QEvent *event) override;

    private:
        enum Gesture : int {
            Idle,
            WaitingRelease,
            PreparingMove,
            Moving,
            Resizing,
        };
        Q_ENUM(Gesture)

        /**
         * @brief Observes the size constraints and the state of a window.
         *
         * A change of either ends the gesture and restores the cursor, also without a mouse event.
         */
        void observe(QWindow *window);

        PlatformBackend *const m_backend;
        const bool m_resizeBorder;
        Gesture m_gesture = Idle;
        bool m_menuPress = false;
        QPointer<QWindow> m_observedWindow;

        Q_DISABLE_COPY_MOVE(CaptionInputFilter)
    };

}
