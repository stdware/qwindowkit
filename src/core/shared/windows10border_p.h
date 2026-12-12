/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QObject>
#include <QtGui/QColor>

#include <QWKCore/qwkglobal.h>

namespace QWK {

    /**
     * @brief Interface of a backend whose windows need a painted top border on Windows 10.
     *
     * Removing the title bar on Windows 10 also removes the top border of the native frame, which
     * the modules paint in their own paint pipeline. The modules find the interface with
     * @c qobject_cast on the backend, which works across the libraries without RTTI. The Windows
     * backend implements the interface, and tests implement it on other platform plugins.
     */
    class QWK_CORE_EXPORT Windows10Border {
    public:
        virtual ~Windows10Border();

        /** @brief Returns whether the windows of the backend need the painted top border. */
        [[nodiscard]] virtual bool isWindows10BorderNeeded() const = 0;

        /**
         * @brief Returns the color of the border in the current activation state, queried on the
         *        GUI thread, or an invalid color if the window does not exist.
         */
        [[nodiscard]] virtual QColor windows10BorderColor() const = 0;

        /** @brief Paints the top border with GDI, which makes DWM show the native border. */
        virtual void drawWindows10BorderNative() = 0;

        /**
         * @brief Applies the frame margins of an activation state.
         *
         * The inactive border requires a temporary extension over the whole title bar.
         */
        virtual void setWindows10BorderActive(bool active) = 0;

        /**
         * @brief Records whether a module paints the border, which extends the frame by one pixel
         *        at the top.
         */
        virtual void setWindows10BorderPainted(bool painted) = 0;

    protected:
        Windows10Border() = default;

    private:
        Q_DISABLE_COPY_MOVE(Windows10Border)
    };

}

Q_DECLARE_INTERFACE(QWK::Windows10Border, "org.stdware.qwindowkit.Windows10Border")
