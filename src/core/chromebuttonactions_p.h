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

#include <QtCore/QHash>
#include <QtGui/QWindow>

#include <optional>

#include <QWKCore/windowchrome.h>

namespace QWK {

    /** @brief Window actions and button handlers shared by all attachments of a host. */
    class QWK_CORE_EXPORT ChromeButtonActions final {
    public:
        explicit ChromeButtonActions(WindowChromePrivate *host);
        ~ChromeButtonActions();
        using Role = WindowChrome::Role;
        using ButtonActivation = WindowChrome::ButtonActivation;
        using ButtonHandler = WindowChrome::ButtonHandler;
        [[nodiscard]] ButtonHandler handler(Role role) const {
            return m_buttonHandlers.value(role);
        }
        void setHandler(Role role, const ButtonHandler &handler);
        void activate(Role role, ButtonActivation activation);
        void performDefault(Role role, ButtonActivation activation);
        [[nodiscard]] bool maximizeEnabled() const;
        /** @brief Returns whether the platform window is applying the StayOnTop action. */
        [[nodiscard]] bool isChangingStayOnTop() const {
            // QWindow stores the new flags before emitting flagsChanged. A handler can set flags
            // of its own before the original setFlags() returns.
            return m_flagsBeforeStayOnTop && window() &&
                   window()->flags() == *m_flagsBeforeStayOnTop;
        }
        /**
         * @brief Toggles the maximized state, as a double click on the caption requests.
         *
         * @return @c false without a change if the window is fixed or in full screen, or if its
         *         flags omit the maximize hint with explicit decorations or a different window
         *         type. Returns @c true otherwise.
         */
        bool toggleMaximized();

        /** @brief Updates the availability of the maximize button after a host change. */
        void updateMaximizeButton();

        /** @brief Returns whether a button handler replaces the default action of a role. */
        [[nodiscard]] bool hasButtonHandler(WindowChrome::Role role) const;

    private:
        [[nodiscard]] QWindow *window() const;
        WindowChromePrivate *const m_owner;
        /**
         * @brief Closes the window as the close button of the system does.
         *
         * The close event is spontaneous, and Qt rejects it while a modal window blocks the
         * window.
         */
        void closeWindow();

        /**
         * @brief Returns the global position of the system menu that a click on WindowIcon opens.
         *
         * @return The bottom left corner of the first visible item with the role WindowIcon, or
         *         the top left corner of the window if no visible item has the role.
         */
        [[nodiscard]] QPoint windowIconMenuPosition() const;
        [[nodiscard]] bool canToggleMaximized() const;
        QHash<WindowChrome::Role, WindowChrome::ButtonHandler> m_buttonHandlers;
        bool m_maximizeButtonEnabled = false;
        std::optional<Qt::WindowFlags> m_flagsBeforeStayOnTop = std::nullopt;

        Q_DISABLE_COPY_MOVE(ChromeButtonActions)
    };

}
