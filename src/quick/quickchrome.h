/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file quickchrome.h
 * @brief Window chrome of a @c QQuickWindow.
 */

#pragma once

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

#include <QWKCore/windowchrome.h>
#include <QWKQuick/qwkquickglobal.h>

namespace QWK {

    class QuickChromePrivate;

    /**
     * @brief Window chrome of a @c QQuickWindow.
     *
     * QML uses the attached type @c WindowChrome of the module @c QWindowKit, which this class
     * implements. An item declares its role with the attached property @c WindowChrome.role, and
     * a window sets the other properties of WindowChrome with attached properties of the same
     * names. An attached property of an item applies to the window of the item. The first role or
     * window property that is set creates the window chrome of the window, and the attached
     * properties can be set in any order and before the item is added to a window.
     *
     * @code
     * import QtQuick
     * import QWindowKit
     *
     * Window {
     *     color: "transparent"
     *     WindowChrome.effect: WindowChrome.Mica
     *
     *     TitleBar {
     *         width: parent.width
     *     }
     * }
     * @endcode
     *
     * A hit test follows reverse paint order, including negative z values, transforms, containment
     * masks and ancestor clips. An unmarked decoration is transparent to hit testing. A receiver
     * of left mouse presses blocks the roles behind it. A receiver within a system button inherits
     * the button role unless it declares a role of its own.
     *
     * The QML types @c TitleBar and @c WindowButton declare their own roles. On macOS,
     * @c TitleBar reserves space for visible native buttons. A standalone @c WindowButton
     * draws its own glyph regardless of native button placement.
     */
    class QWK_QUICK_EXPORT QuickChrome : public WindowChrome {
        Q_OBJECT
        Q_DECLARE_PRIVATE(QuickChrome)
    public:
        /**
         * @brief Destroys the window chrome and restores the system title bar of the window.
         */
        ~QuickChrome() override;

        /**
         * @brief Returns the window chrome of a window, and creates it if the window has none.
         *
         * @param window The window.
         * @return The window chrome, or @c nullptr if @a window is null or a callback destroys
         *         the chrome during creation.
         */
        static QuickChrome *of(QQuickWindow *window);

        /**
         * @brief Returns the window chrome of a window without creating one.
         *
         * @param window The window.
         * @return The window chrome, or @c nullptr if @a window has none.
         */
        [[nodiscard]] static QuickChrome *find(const QQuickWindow *window);

        /**
         * @brief Returns the role of an item.
         *
         * @param item The item.
         * @return The role set with setRole() or with the attached property, or NoRole.
         */
        [[nodiscard]] static Role role(const QQuickItem *item);

        /**
         * @brief Sets the role of an item, as the attached property @c WindowChrome.role does.
         *
         * The role applies to the hit area of the item under the rules of QuickChrome. If the
         * item belongs to a window, or once it is added to one, the function creates the window
         * chrome of the window.
         *
         * @param item The item.
         * @param role The role, or NoRole to remove the role.
         */
        static void setRole(QQuickItem *item, Role role);

        /**
         * @brief Removes the role without creating an attached object.
         *
         * @param item The item.
         */
        static void resetRole(QQuickItem *item);

        /**
         * @brief Returns the window that the window chrome belongs to.
         *
         * @return The window, which is the parent of the window chrome.
         */
        [[nodiscard]] QQuickWindow *quickWindow() const;

    protected:
        /**
         * @brief Handles an event of the window chrome.
         *
         * @param event The event.
         * @return The result of the base class.
         */
        bool event(QEvent *event) override;

        /**
         * @brief Constructs the window chrome of a window with its private implementation.
         *
         * @param d The private implementation, which the window chrome owns.
         * @param window The window, which becomes the parent of the window chrome.
         */
        QuickChrome(QuickChromePrivate &d, QQuickWindow *window);

    private:
        Q_DISABLE_COPY_MOVE(QuickChrome)
    };

}
