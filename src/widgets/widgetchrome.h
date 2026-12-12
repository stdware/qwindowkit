/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file widgetchrome.h
 * @brief Window chrome of a top-level @c QWidget.
 */

#pragma once

#include <QtWidgets/QWidget>

#include <QWKCore/windowchrome.h>
#include <QWKWidgets/qwkwidgetsglobal.h>

namespace QWK {

    class WidgetChromePrivate;

    /**
     * @brief Window chrome of a top-level @c QWidget.
     *
     * of() returns the window chrome of the window of a widget and creates it on the first call.
     * The widgets of the window declare their roles with setRole(), in any order and also before
     * they are added to the window. A hit test finds the deepest widget that Qt would deliver the
     * mouse input to, and uses the role of the nearest enabled widget with a role on its parent
     * chain. The hit test therefore respects hidden widgets, masks and
     * @c Qt::WA_TransparentForMouseEvents in the same way as the mouse input of Qt.
     *
     * TitleBar provides a complete title bar that declares its roles itself.
     *
     * @code
     * MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
     *     QWK::WidgetChrome::of(this)->setEffect(QWK::WindowChrome::Mica);
     *     QWK::WidgetChrome::setRole(titleBar, QWK::WindowChrome::Caption);
     *     QWK::WidgetChrome::setRole(menuBar, QWK::WindowChrome::Interactive);
     *     QWK::WidgetChrome::setRole(closeButton, QWK::WindowChrome::Close);
     * }
     * @endcode
     *
     * @par Dynamic property
     * The role of a widget is stored in its dynamic property @c qwkChromeRole, which Qt Designer
     * can set as well. The property holds the value of the role as an @c int, or the name of the
     * role as a string, such as @c "Caption". Qt Designer marks a string property as translatable
     * by default, and uic then passes the string through @c QCoreApplication::translate(),
     * therefore a string property is marked as not translatable.
     *
     * @par macOS
     * The content of the window extends over the title bar. The window chrome disables
     * @c Qt::WA_ContentsMarginsRespectsSafeArea on the window, so that a layout places the title
     * bar at the top edge, and restores the attribute when the window chrome is disabled.
     *
     * @par Windows 10
     * If the system borders are enabled, the window chrome paints the top border of the window,
     * which the system removes together with the title bar.
     */
    class QWK_WIDGETS_EXPORT WidgetChrome : public WindowChrome {
        Q_OBJECT
        Q_DECLARE_PRIVATE(WidgetChrome)
    public:
        /**
         * @brief Destroys the window chrome and restores the system title bar of the window.
         */
        ~WidgetChrome() override;

        /**
         * @brief Returns the window chrome of the window of a widget, and creates it if the window
         *        has none.
         *
         * A call at the beginning of the constructor of the window avoids a visible system title
         * bar. A call after the window is shown removes the system title bar at that time, and
         * changes the geometry of the window on macOS.
         *
         * @param widget The window or a widget in it.
         * @return The window chrome of @c widget->window(), or @c nullptr if @a widget is null
         *         or a callback destroys the chrome during creation.
         */
        static WidgetChrome *of(QWidget *widget);

        /**
         * @brief Returns the window chrome of the window of a widget without creating one.
         *
         * @param widget The window or a widget in it.
         * @return The window chrome, or @c nullptr if the window has none.
         */
        [[nodiscard]] static WidgetChrome *find(const QWidget *widget);

        /**
         * @brief Returns the role of a widget.
         *
         * @param widget The widget.
         * @return The role set with setRole() or with the dynamic property, or NoRole.
         */
        [[nodiscard]] static Role role(const QWidget *widget);

        /**
         * @brief Sets the role of a widget.
         *
         * The role applies to the widget and to its descendants without a role of their own. The
         * function can be called before the widget is added to a window.
         *
         * @param widget The widget.
         * @param role The role, or NoRole to remove the role.
         */
        static void setRole(QWidget *widget, Role role);

        /**
         * @brief Removes the dynamic role property of a widget.
         *
         * @param widget The widget.
         */
        static void resetRole(QWidget *widget);

        /**
         * @brief Returns the window that the window chrome belongs to.
         *
         * @return The top-level widget, which is the parent of the window chrome.
         */
        [[nodiscard]] QWidget *widget() const;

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
         * @param window The top-level widget, which becomes the parent of the window chrome.
         */
        WidgetChrome(WidgetChromePrivate &d, QWidget *window);

    private:
        Q_DISABLE_COPY_MOVE(WidgetChrome)
    };

}
