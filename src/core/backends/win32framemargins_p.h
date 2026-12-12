/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QMargins>
#include <QtCore/QRect>
#include <utility>

#include <QWKCore/qwkglobal.h>

namespace QWK {

    class PlatformBackend;
    class Win32DwmApi;

    /*
     * Margins by which DWM extends the frame of one window into the client area. Each successful
     * extension increments the revision, so that a caller can detect an extension made by a
     * callback during its own call. The inactive Windows 10 border temporarily extends the frame
     * over the whole title bar without changing the requested margins.
     */
    class Win32FrameMargins final {
    public:
        explicit Win32FrameMargins(PlatformBackend *backend, Win32DwmApi &dwm);
        ~Win32FrameMargins();

        // Forgets the applied margins and the border state, for a new native window.
        void reset();
        /** @brief Applies the base margins including the inactive border adjustment. */
        bool applyBase();
        bool setPainted(bool painted) {
            return std::exchange(m_windows10BorderPainted, painted) != painted;
        }

        [[nodiscard]] QMargins applied() const {
            return m_applied;
        }

        /*
         * Extends the frame by margins through Win32DwmApi::extendFrameMargins(). Returns
         * false if the extension fails, and if the backend, its native window or the revision
         * changes during the call.
         */
        bool apply(const QMargins &margins);

        void setWindows10BorderInactive(bool inactive) {
            m_windows10BorderInactive = inactive;
        }

    private:
        PlatformBackend *const m_backend;
        Win32DwmApi &m_dwm;
        [[nodiscard]] QMargins baseFrameMargins() const;
        [[nodiscard]] QRect windowFrameRect() const;
        bool m_windows10BorderPainted = false;
        QMargins m_applied;
        quint64 m_revision = 0;
        bool m_windows10BorderInactive = false;

        Q_DISABLE_COPY_MOVE(Win32FrameMargins)
    };

}
