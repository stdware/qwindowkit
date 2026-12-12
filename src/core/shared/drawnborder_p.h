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

    class WindowChromePrivate;

    /** @brief Observes and applies the border of a window without a system border. */
    class QWK_CORE_EXPORT DrawnBorder : public QObject {
        Q_OBJECT
    public:
        explicit DrawnBorder(WindowChromePrivate *host);
        ~DrawnBorder() override;

        /**
         * @brief Returns the color of the border that a module draws around the window.
         *
         * @return The border color of the activation state of the window if the backend exists
         *         and keeps no system border, the window exists and is neither maximized nor in
         *         full screen, and the border width is greater than 0, and an invalid color
         *         otherwise.
         */
        [[nodiscard]] static QColor colorFor(const WindowChromePrivate &host);

        /** @brief Starts observation after the host owns the fully constructed component. */
        void start();

    protected:
        void update();
        bool eventFilter(QObject *object, QEvent *event) override;

    private:
        /** @brief Updates the geometry and appearance and returns whether the border is visible. */
        [[nodiscard]] virtual bool render(const QColor &color, qreal width, qreal radius) = 0;

        WindowChromePrivate *const m_host;
        bool m_updating = false;
        bool m_updatePending = false;

        Q_DISABLE_COPY_MOVE(DrawnBorder)
    };

}
