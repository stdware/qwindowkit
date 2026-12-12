/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file titlebar.h
 * @brief Ready-made title bar widget.
 */

#pragma once

#include <QtWidgets/QWidget>

#include <QWKCore/windowchrome.h>
#include <QWKWidgets/qwkwidgetsglobal.h>

#include <memory>

QT_BEGIN_NAMESPACE
class QAbstractButton;
class QLabel;
QT_END_NAMESPACE

namespace QWK {

    class TitleBarPrivate;

    /**
     * @brief Title bar of a window with the window icon, the title and the system buttons.
     *
     * The title bar declares its own roles: the title bar is the caption, the icon button and the
     * help, stay-on-top, full screen, minimize, maximize and close buttons have their system button
     * roles, and the menu widget is interactive. The window chrome performs the actions of the
     * buttons, which WindowChrome::Role describes, and WindowChrome::setButtonHandler() replaces
     * an action. A mouse release already handled by the window chrome performs the action once.
     *
     * The title bar shows the title and the icon of its window. The minimize, maximize, close and
     * help buttons have accessible names and accept keyboard focus. The title uses plain text.
     * The buttons are disabled with the chrome. The maximize button also follows
     * WindowChrome::isMaximizeButtonEnabled(). The minimize, maximize, close and
     * help buttons are visible if the window flags contain @c Qt::WindowMinimizeButtonHint,
     * @c Qt::WindowMaximizeButtonHint, @c Qt::WindowCloseButtonHint and
     * @c Qt::WindowContextHelpButtonHint. Qt has no hint for a stay-on-top button, therefore
     * stayOnTopButtonVisible controls that button. fullScreenButtonVisible controls the full
     * screen button, because @c QWidget adds @c Qt::WindowFullscreenButtonHint to the default
     * flags of every window for the zoom button of macOS, and the platform plugin of Windows
     * removes the hint. The stay-on-top button is checked while the flags contain
     * @c Qt::WindowStaysOnTopHint. Maximize and full screen are command buttons. Their glyphs
     * and accessible names change to Restore and Exit full screen in the corresponding states.
     *
     * The buttons act only on a window with a window chrome. A mouse click reaches the window
     * chrome directly, and a click without a mouse release, which @c QAbstractButton::click(), the
     * keyboard and the accessibility press action produce, is passed on with
     * WindowChrome::activateButton().
     *
     * The title bar does not create the window chrome, therefore the window calls
     * WidgetChrome::of() itself. If the window chrome provides native window buttons, which is the
     * case on macOS, the title bar hides the icon and its own system buttons and reserves an area
     * with the role NativeButtonArea for the native buttons at the leading edge. If the native
     * buttons are hidden through WindowChrome::nativeButtonsVisible, the title bar shows its own
     * buttons instead.
     *
     * The child widgets have object names, which style sheets select: @c qwk-title-label,
     * @c qwk-icon-button, @c qwk-help-button, @c qwk-stay-on-top-button,
     * @c qwk-full-screen-button, @c qwk-minimize-button, @c qwk-maximize-button,
     * @c qwk-close-button and @c qwk-native-button-area. The icons are the standard icons of the
     * style at the construction, and the stay-on-top and full screen icons, for which the styles
     * have no standard icon, are drawn in the window text color of the palette. button() returns
     * the buttons, whose icons can be replaced. The maximize, full screen and stay-on-top icons
     * use @c QIcon::On for the active window state.
     *
     * @code
     * auto titleBar = new QWK::TitleBar(this);
     * titleBar->setMenuWidget(menuBar());
     * setMenuWidget(titleBar);
     * QWK::WidgetChrome::of(this);
     * @endcode
     */
    class QWK_WIDGETS_EXPORT TitleBar : public QWidget {
        Q_OBJECT
        Q_DECLARE_PRIVATE(TitleBar)

        /**
         * @brief Widget between the icon and the title, usually a menu bar.
         *
         * The title bar takes ownership of the widget and declares it interactive. The default is
         * @c nullptr.
         */
        Q_PROPERTY(QWidget *menuWidget READ menuWidget WRITE setMenuWidget RESET resetMenuWidget
                       NOTIFY menuWidgetChanged FINAL)

        /**
         * @brief Whether the stay-on-top button is visible.
         *
         * The default is @c false. The button is hidden while the native window buttons are shown.
         */
        Q_PROPERTY(bool stayOnTopButtonVisible READ isStayOnTopButtonVisible WRITE
                       setStayOnTopButtonVisible RESET resetStayOnTopButtonVisible NOTIFY
                           stayOnTopButtonVisibleChanged FINAL)

        /**
         * @brief Whether the full screen button is visible.
         *
         * The default is @c false. The button is hidden while the native window buttons are shown.
         */
        Q_PROPERTY(bool fullScreenButtonVisible READ isFullScreenButtonVisible WRITE
                       setFullScreenButtonVisible RESET resetFullScreenButtonVisible NOTIFY
                           fullScreenButtonVisibleChanged FINAL)

    public:
        /**
         * @brief Constructs a title bar.
         *
         * @param parent The parent widget, usually the window or a widget in it.
         */
        explicit TitleBar(QWidget *parent = nullptr);

        /**
         * @brief Destroys the title bar.
         */
        ~TitleBar() override;

        /**
         * @brief Returns the menu widget.
         *
         * @return The widget set with setMenuWidget(), or @c nullptr.
         */
        [[nodiscard]] QWidget *menuWidget() const;

        /**
         * @brief Sets the widget between the icon and the title.
         *
         * A previous menu widget is deleted. A replacement during deletion takes precedence.
         * The title bar and its ancestors are rejected to prevent ownership cycles.
         * The menu bar of a @c QMainWindow is passed before
         * @c QMainWindow::setMenuWidget() installs the title bar, because @c QMainWindow deletes
         * a menu bar that another menu widget replaces.
         *
         * @param widget The widget, or @c nullptr to remove the menu widget.
         */
        void setMenuWidget(QWidget *widget);

        /** @brief Removes and deletes the current menu widget. */
        void resetMenuWidget();

        /**
         * @brief Returns whether the stay-on-top button is visible.
         *
         * @return The value of the property stayOnTopButtonVisible.
         */
        [[nodiscard]] bool isStayOnTopButtonVisible() const;

        /**
         * @brief Sets whether the stay-on-top button is visible.
         *
         * @param visible The new value of the property stayOnTopButtonVisible.
         */
        void setStayOnTopButtonVisible(bool visible);

        /** @brief Hides the stay-on-top button. */
        void resetStayOnTopButtonVisible();

        /**
         * @brief Returns whether the full screen button is visible.
         *
         * @return The value of the property fullScreenButtonVisible.
         */
        [[nodiscard]] bool isFullScreenButtonVisible() const;

        /**
         * @brief Sets whether the full screen button is visible.
         *
         * @param visible The new value of the property fullScreenButtonVisible.
         */
        void setFullScreenButtonVisible(bool visible);

        /** @brief Hides the full screen button. */
        void resetFullScreenButtonVisible();

        /**
         * @brief Returns the button of a system button role.
         *
         * The window icon button follows the window icon until the application assigns a
         * different icon to the button.
         *
         * @param role A system button role of WindowChrome::Role.
         * @return The button, or @c nullptr for another role.
         */
        [[nodiscard]] QAbstractButton *button(WindowChrome::Role role) const;

        /**
         * @brief Returns the label that shows the title of the window.
         *
         * @return The label, which the title bar owns.
         */
        [[nodiscard]] QLabel *titleLabel() const;

        /**
         * @brief Returns the widget with the role NativeButtonArea.
         *
         * The widget is visible only while the native window buttons are shown.
         *
         * @return The widget, which the title bar owns.
         */
        [[nodiscard]] QWidget *nativeButtonArea() const;

    Q_SIGNALS:
        /**
         * @brief Emitted after the widget between the icon and the title has changed, also if the
         *        widget has been destroyed.
         */
        void menuWidgetChanged(QWidget *widget);

        /** @brief Emitted after the visibility of the stay-on-top button has changed. */
        void stayOnTopButtonVisibleChanged(bool visible);

        /** @brief Emitted after the visibility of the full screen button has changed. */
        void fullScreenButtonVisibleChanged(bool visible);

    protected:
        bool event(QEvent *event) override;

        /**
         * @brief Constructs the title bar with its private implementation.
         *
         * @param d The private implementation, which the title bar owns.
         * @param parent The parent widget.
         */
        TitleBar(TitleBarPrivate &d, QWidget *parent);

        /**
         * @brief Private implementation of the title bar.
         */
        const std::unique_ptr<TitleBarPrivate> d_ptr;

    private:
        Q_DISABLE_COPY_MOVE(TitleBar)
    };

}
