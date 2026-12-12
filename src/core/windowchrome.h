/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file windowchrome.h
 * @brief Window chrome of a top-level window: the custom title bar and the native window effects.
 */

#pragma once

#include <QtCore/QObject>
#include <QtCore/QPoint>
#include <QtGui/QColor>

#include <QWKCore/qwkglobal.h>

#include <functional>
#include <memory>

QT_BEGIN_NAMESPACE
class QWindow;
QT_END_NAMESPACE

namespace QWK {

    class WindowChromePrivate;

    /**
     * @brief Window chrome of one top-level window.
     *
     * The window chrome removes the system title bar of a window and keeps the system behaviors
     * that depend on it: moving by dragging the title bar, resizing at the window edges, the system
     * menu, double-click maximization, and the Snap Layout of Windows 11. The application draws
     * the title bar as ordinary content and declares the role of each part of it, for example the
     * draggable caption and the close button. The window chrome also applies the native window
     * effects of the platform, such as Mica on Windows 11 and Liquid Glass on macOS 26.
     *
     * A window has at most one window chrome. of() creates it on the first call and returns the
     * same object afterwards. The window chrome is a child of its host, which is the @c QWindow,
     * the @c QWidget or the @c QQuickWindow, and is destroyed with the host. Destroying the window
     * chrome or disabling it with setEnabled() restores the system title bar. The settings are
     * kept across a recreation of the native window and applied to the new native window.
     *
     * The modules provide derived classes: WidgetChrome for a top-level @c QWidget and QuickChrome
     * for a @c QQuickWindow. of() returns an object of the derived class for the window of a
     * widget and for a @c QQuickWindow if the corresponding module is loaded.
     *
     * @par Roles and hit tests
     * A hit test maps a window position to a role. Caption permits window dragging.
     * Interactive preserves normal input delivery and is the fallback for an unassigned point.
     * System button roles identify actions. WidgetChrome and QuickChrome define the rules for
     * descendants and overlapping controls. A custom function set with setHitTestFunction()
     * takes precedence over item roles.
     *
     * @par System buttons
     * A click on a point with a system button role performs the action of the role, whether the
     * item is a button of TitleBar or a button of the application: the window chrome recognizes a
     * left press and a left release on the same role and calls activateButton(). The default
     * action of each role is described with the role, and setButtonHandler() replaces it. An
     * application therefore does not connect the click of such an item to the same action, which
     * would perform the action twice.
     *
     * @code
     * auto chrome = QWK::WindowChrome::of(window);
     * chrome->setHitTestFunction([](QPoint pos) {
     *     return pos.y() < 32 ? QWK::WindowChrome::Caption : QWK::WindowChrome::NoRole;
     * });
     * chrome->setEffect(QWK::WindowChrome::Mica);
     * @endcode
     */
    class QWK_CORE_EXPORT WindowChrome : public QObject {
        Q_OBJECT
        Q_DECLARE_PRIVATE(WindowChrome)

        /**
         * @brief Whether the window chrome replaces the system title bar.
         *
         * The default is @c true. Setting @c false restores the system title bar and the native
         * frame and removes the native effects. It also cancels pending presses, delayed icon
         * clicks and queued input actions. Setting @c true again applies all settings.
         */
        Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled RESET resetEnabled NOTIFY
                       enabledChanged FINAL)

        /**
         * @brief Whether the maximize button has an available action on the enabled chrome.
         *
         * A custom handler replaces the default action. Button visibility follows the window
         * flags independently of this property.
         */
        Q_PROPERTY(bool maximizeButtonEnabled READ isMaximizeButtonEnabled NOTIFY
                       maximizeButtonEnabledChanged FINAL)

        /**
         * @brief Requested native window effect.
         *
         * The value is kept independently of whether the platform supports the effect, and is
         * applied whenever the window chrome is enabled and the native window exists. The default
         * is NoEffect. activeEffect reports the applied effect.
         *
         * An effect is visible only through the parts of the window that the application paints
         * transparently. A @c QQuickWindow requires a transparent color, and a widget window
         * requires @c Qt::WA_TranslucentBackground or a transparent background.
         */
        Q_PROPERTY(
            Effect effect READ effect WRITE setEffect RESET resetEffect NOTIFY effectChanged FINAL)

        /**
         * @brief Native effect currently applied to the window.
         *
         * The value is NoEffect if the chrome is disabled, the native window is absent or
         * the platform cannot apply the request. On Windows, failure to remove the previous
         * effect preserves its last confirmed value and prevents replacement. The logging
         * category @c qwindowkit reports failures.
         *
         * Settings take effect before their change signals. Consequently, activeEffectChanged()
         * can precede effectChanged() or enabledChanged() for the same update.
         */
        Q_PROPERTY(Effect activeEffect READ activeEffect NOTIFY activeEffectChanged FINAL)

        /**
         * @brief Tint color of the effect.
         *
         * The tint applies to LiquidGlass and LiquidGlassClear. An invalid color, which is the
         * default, and a fully transparent color apply no tint.
         */
        Q_PROPERTY(QColor effectTint READ effectTint WRITE setEffectTint RESET resetEffectTint
                       NOTIFY effectTintChanged FINAL)

        /**
         * @brief Corner radius of the effect in device-independent pixels.
         *
         * The radius applies to LiquidGlass and LiquidGlassClear. Negative and non-finite values
         * are treated as 0. The default of 0 preserves the system corner radius.
         */
        Q_PROPERTY(qreal effectCornerRadius READ effectCornerRadius WRITE setEffectCornerRadius
                       RESET resetEffectCornerRadius NOTIFY effectCornerRadiusChanged FINAL)

        /**
         * @brief Requested corner style of the native window.
         *
         * The default is DefaultCorners. Only the Windows 11 backend supports the preference.
         * DWM determines the actual shape and can omit rounding, for example on a maximized
         * window. The preference is independent of effectCornerRadius.
         */
        Q_PROPERTY(CornerPreference windowCornerPreference READ windowCornerPreference WRITE
                       setWindowCornerPreference RESET resetWindowCornerPreference NOTIFY
                           windowCornerPreferenceChanged FINAL)

        /**
         * @brief Color of the window border while the window is active.
         *
         * The color applies if isFeatureSupported() returns @c true for BorderColor. On Windows
         * with the system border, DWM colors the system border. A window without a system border
         * receives a border of borderWidth that WidgetChrome or QuickChrome draws inside the edges
         * of the window, except while the window is maximized or in full screen. A plain
         * @c QWindow host draws no border. An invalid color, which is the default, keeps the
         * border color of the system and draws no border.
         */
        Q_PROPERTY(QColor borderColor READ borderColor WRITE setBorderColor RESET resetBorderColor
                       NOTIFY borderColorChanged FINAL)

        /**
         * @brief Color of the window border while the window is inactive.
         *
         * An invalid color, which is the default, applies borderColor in both states.
         */
        Q_PROPERTY(QColor inactiveBorderColor READ inactiveBorderColor WRITE setInactiveBorderColor
                       RESET resetInactiveBorderColor NOTIFY inactiveBorderColorChanged FINAL)

        /**
         * @brief Width of the drawn window border in device-independent pixels.
         *
         * The width applies to the border that the window chrome draws. The border that DWM
         * colors keeps the width of the system. Negative and non-finite values are treated as 0.
         * A width of 0 disables the drawn border. The default is 1.
         */
        Q_PROPERTY(qreal borderWidth READ borderWidth WRITE setBorderWidth RESET resetBorderWidth
                       NOTIFY borderWidthChanged FINAL)

        /**
         * @brief Whether the backend handles automatic system menu requests.
         *
         * The default is @c true. The setting controls right clicks on the caption on supported
         * backends and Alt+Space handling by the Windows backend. It does not disable explicit
         * calls to showSystemMenu() or shortcuts handled by an external window manager.
         */
        Q_PROPERTY(bool systemMenuEnabled READ isSystemMenuEnabled WRITE setSystemMenuEnabled RESET
                       resetSystemMenuEnabled NOTIFY systemMenuEnabledChanged FINAL)

        /**
         * @brief Whether the native window buttons are visible.
         *
         * The default is @c true. The setting applies if isFeatureSupported() returns @c true for
         * NativeButtons. The native buttons are centered in the item with the role
         * NativeButtonArea if such an item exists, and keep their native position otherwise.
         */
        Q_PROPERTY(
            bool nativeButtonsVisible READ isNativeButtonsVisible WRITE setNativeButtonsVisible
                RESET resetNativeButtonsVisible NOTIFY nativeButtonsVisibleChanged FINAL)

    public:
        /**
         * @brief Role of a part of the window.
         *
         * The system button roles are WindowIcon, Help, StayOnTop, Minimize, Maximize, FullScreen
         * and Close. Each of them has a default action, which performDefaultButtonAction()
         * performs.
         */
        enum Role : int {
            /**
             * No explicit role. A hit test function returns this value to defer to the items.
             */
            NoRole,

            /**
             * Draggable caption. A left double-click toggles maximization if the default
             * maximize action is available. A right click requests the system menu if
             * automatic menu handling is enabled and the backend supports SystemMenu.
             */
            Caption,

            /**
             * Ordinary content, which receives the mouse input, for example a menu bar or a
             * search field inside the caption.
             */
            Interactive,

            /**
             * Window icon. The default single-click action requests the system menu on
             * supported backends. A double-click requests window closure. The chrome defers
             * a single click until the double-click interval expires. On Windows, native icon
             * handling opens the menu on press unless a custom handler replaces it.
             */
            WindowIcon,

            /**
             * Help button, which requests the What's This mode, as the help button of the window
             * frame does on Windows and X11. Qt sends @c QEvent::EnterWhatsThisMode to the
             * application, and a @c QApplication calls @c QWhatsThis::enterWhatsThisMode(). An
             * application without Qt Widgets receives the event only.
             */
            Help,

            /**
             * Stay-on-top button, which toggles @c Qt::WindowStaysOnTopHint. The window remains
             * visible, and its native window is not recreated.
             */
            StayOnTop,

            /**
             * Minimize button, which minimizes the window. A maximized window returns to the
             * maximized state when it is restored.
             */
            Minimize,

            /**
             * Maximize button, which toggles the maximized state under the conditions of a double
             * click on the caption: the window is resizable, is not in full screen, and its flags
             * contain @c Qt::WindowMaximizeButtonHint or specify @c Qt::Window without decoration
             * hints. On Windows 11, hovering the button opens the Snap Layout.
             */
            Maximize,

            /**
             * Full screen button, which toggles the full screen state. A window that was maximized
             * before returns to the maximized state.
             */
            FullScreen,

            /**
             * Close button, which closes the window with a spontaneous close event, as the close
             * button of the system does. Qt rejects the close event while a modal window blocks
             * the window.
             */
            Close,

            /**
             * Area in which the native window buttons are centered. A hit test ignores the area,
             * therefore the role of its ancestor applies.
             */
            NativeButtonArea,
        };
        Q_ENUM(Role)

        /**
         * @brief Native window effect.
         *
         * isEffectSupported() reports whether the platform supports an effect.
         */
        enum Effect : int {
            /** No effect. */
            NoEffect,

            /**
             * Blur behind the window. Windows and macOS. On macOS, the appearance of the blur
             * follows the color scheme of the window.
             */
            Blur,

            /** Acrylic backdrop. Windows 11. */
            Acrylic,

            /** Mica backdrop. Windows 11. */
            Mica,

            /** Mica Alt backdrop. Windows 11 22H2 and later. */
            MicaAlt,

            /** Regular Liquid Glass. macOS 26 and later. */
            LiquidGlass,

            /** Clear Liquid Glass. macOS 26 and later. */
            LiquidGlassClear,
        };
        Q_ENUM(Effect)

        /** @brief Corner preference of the native window on Windows 11. */
        enum CornerPreference : int {
            /** The system determines the corner style. */
            DefaultCorners = 0,
            /** The window has square corners. */
            SquareCorners = 1,
            /** The window has rounded corners if the system permits rounding. */
            RoundedCorners = 2,
            /** The window has rounded corners with a smaller radius if rounding is available. */
            SmallRoundedCorners = 3,
        };
        Q_ENUM(CornerPreference)

        /**
         * @brief Optional capability of the platform.
         */
        enum Feature : int {
            /**
             * System menu of the window, opened by showSystemMenu() and by the caption.
             * Windows, X11 and Wayland.
             */
            SystemMenu,

            /** Native window buttons, which nativeButtonsVisible controls. macOS. */
            NativeButtons,

            /**
             * Custom color of the window border, which borderColor and inactiveBorderColor set.
             * Windows 11 with the system border, where DWM colors the border, and every window
             * without a system border, where the window chrome draws the border: Windows with
             * disabled system borders, X11, Wayland and the Qt backend.
             */
            BorderColor,

            /** Native window corner style, set by windowCornerPreference. Windows 11. */
            WindowCornerPreference,
        };
        Q_ENUM(Feature)

        /**
         * @brief Activation of a system button.
         */
        enum ButtonActivation : int {
            /** Click. */
            Click,

            /**
             * Double click. Only WindowIcon reports a double click, because a double click on
             * another system button consists of two clicks.
             */
            DoubleClick,
        };
        Q_ENUM(ButtonActivation)

        /**
         * @brief Function that replaces the default action of a system button role.
         *
         * The function receives the activation. For a click on an item, it runs from the event
         * loop after the input event, therefore it can close or destroy the window. A direct call
         * of activateButton() runs it within the call.
         */
        using ButtonHandler = std::function<void(QWK::WindowChrome::ButtonActivation activation)>;

        /**
         * @brief Function that returns the role of a point in window coordinates.
         *
         * The function returns NoRole to defer to the roles of the items. A result of
         * NativeButtonArea is treated as NoRole.
         */
        using HitTestFunction = std::function<Role(QPoint scenePos)>;

        /**
         * @brief Destroys the window chrome and restores the system title bar of the window.
         */
        ~WindowChrome() override;

        /**
         * @brief Returns the window chrome of a window, and creates it if the window has none.
         *
         * For the window of a widget and for a @c QQuickWindow, the function returns the
         * WidgetChrome or the QuickChrome of the window if QWKWidgets or QWKQuick is loaded.
         *
         * @param window The top-level window.
         * @return The window chrome, or @c nullptr if @a window is null, has a parent or a
         *         callback destroys the chrome during creation.
         */
        static WindowChrome *of(QWindow *window);

        /**
         * @brief Returns the window chrome of a window without creating one.
         *
         * @param window The window.
         * @return The window chrome, or @c nullptr if @a window has none.
         */
        [[nodiscard]] static WindowChrome *find(const QWindow *window);

        /**
         * @brief Returns whether the platform supports an effect.
         *
         * The result depends on the platform plugin of the application and on the version of the
         * operating system. NoEffect is always supported.
         *
         * @param effect The effect.
         * @return Whether setEffect() with @a effect can take effect.
         */
        [[nodiscard]] static bool isEffectSupported(Effect effect);

        /**
         * @brief Returns whether the platform provides an optional capability.
         *
         * The result describes the platform backend. A specific request can still fail, for
         * example if the compositor has no current input serial for the system menu.
         *
         * @param feature The capability.
         * @return Whether the platform plugin of the application provides @a feature.
         */
        [[nodiscard]] static bool isFeatureSupported(Feature feature);

        /**
         * @brief Returns the window of the window chrome.
         *
         * @return The window, or @c nullptr if a widget host has no @c QWindow yet.
         */
        [[nodiscard]] QWindow *window() const;

        /**
         * @brief Returns whether the window chrome replaces the system title bar.
         *
         * @return The value of the property enabled.
         */
        [[nodiscard]] bool isEnabled() const;

        /**
         * @brief Sets whether the window chrome replaces the system title bar.
         *
         * @param enabled The new value of the property enabled.
         */
        void setEnabled(bool enabled);

        /** @brief Restores the enabled state of the window chrome. */
        void resetEnabled();

        /**
         * @brief Returns whether the maximize button has an available action.
         *
         * @return True if the chrome is enabled and either a custom handler is installed for
         *         Maximize or the default maximize action is available. Otherwise returns false.
         */
        [[nodiscard]] bool isMaximizeButtonEnabled() const;

        /**
         * @brief Returns the requested effect.
         *
         * @return The value of the property effect.
         */
        [[nodiscard]] Effect effect() const;

        /**
         * @brief Requests a native window effect.
         *
         * @param effect The effect, or NoEffect to remove the effect.
         */
        void setEffect(Effect effect);

        /** @brief Resets the requested effect to NoEffect. */
        void resetEffect();

        /**
         * @brief Returns the applied native effect.
         *
         * @return The value of the property activeEffect.
         */
        [[nodiscard]] Effect activeEffect() const;

        /**
         * @brief Returns the tint color of the effect.
         *
         * @return The value of the property effectTint.
         */
        [[nodiscard]] QColor effectTint() const;

        /**
         * @brief Sets the tint color of the effect.
         *
         * @param color The color, or an invalid color for no tint.
         */
        void setEffectTint(const QColor &color);

        /** @brief Removes the effect tint. */
        void resetEffectTint();

        /**
         * @brief Returns the corner radius of the effect.
         *
         * @return The value of the property effectCornerRadius.
         */
        [[nodiscard]] qreal effectCornerRadius() const;

        /**
         * @brief Sets the corner radius of the effect.
         *
         * @param radius The radius in device-independent pixels, or 0 for the radius of the system.
         */
        void setEffectCornerRadius(qreal radius);

        /** @brief Restores the system corner radius for the effect. */
        void resetEffectCornerRadius();

        /**
         * @brief Returns the requested corner preference.
         *
         * @return The stored preference even on unsupported platforms, initially DefaultCorners.
         */
        [[nodiscard]] CornerPreference windowCornerPreference() const;

        /**
         * @brief Sets the corner preference of the native window.
         *
         * @param preference The requested style, or DefaultCorners for the system default.
         */
        void setWindowCornerPreference(CornerPreference preference);

        /** @brief Resets the native window corner preference to DefaultCorners. */
        void resetWindowCornerPreference();

        /**
         * @brief Returns the color of the window border.
         *
         * @return The value of the property borderColor.
         */
        [[nodiscard]] QColor borderColor() const;

        /**
         * @brief Sets the color of the window border.
         *
         * @param color The color, or an invalid color for the color of the system.
         */
        void setBorderColor(const QColor &color);

        /** @brief Clears the active border color override. */
        void resetBorderColor();

        /**
         * @brief Returns the color of the window border while the window is inactive.
         *
         * @return The value of the property inactiveBorderColor.
         */
        [[nodiscard]] QColor inactiveBorderColor() const;

        /**
         * @brief Sets the color of the window border while the window is inactive.
         *
         * @param color The color, or an invalid color to apply borderColor in both states.
         */
        void setInactiveBorderColor(const QColor &color);

        /** @brief Restores the use of borderColor for an inactive window. */
        void resetInactiveBorderColor();

        /**
         * @brief Returns the width of the drawn window border.
         *
         * @return The value of the property borderWidth.
         */
        [[nodiscard]] qreal borderWidth() const;

        /**
         * @brief Sets the width of the drawn window border.
         *
         * @param width The width in device-independent pixels, or 0 to draw no border.
         */
        void setBorderWidth(qreal width);

        /** @brief Resets the drawn border width to one device-independent pixel. */
        void resetBorderWidth();

        /**
         * @brief Returns whether automatic system menu handling is enabled.
         *
         * @return The value of the property systemMenuEnabled.
         */
        [[nodiscard]] bool isSystemMenuEnabled() const;

        /**
         * @brief Sets whether automatic system menu handling is enabled.
         *
         * @param enabled The new value of the property systemMenuEnabled.
         */
        void setSystemMenuEnabled(bool enabled);

        /** @brief Enables automatic system menu requests. */
        void resetSystemMenuEnabled();

        /**
         * @brief Returns whether the native window buttons are visible.
         *
         * @return The value of the property nativeButtonsVisible.
         */
        [[nodiscard]] bool isNativeButtonsVisible() const;

        /**
         * @brief Sets whether the native window buttons are visible.
         *
         * @param visible The new value of the property nativeButtonsVisible.
         */
        void setNativeButtonsVisible(bool visible);

        /** @brief Restores the visibility of the native window buttons. */
        void resetNativeButtonsVisible();

        /**
         * @brief Returns the hit test function.
         *
         * @return The function set with setHitTestFunction(), or an empty function.
         */
        [[nodiscard]] HitTestFunction hitTestFunction() const;

        /**
         * @brief Sets a function that determines the role of a point before the roles of the
         *        items.
         *
         * The function is called for every hit test, also from the window procedure on Windows,
         * and must therefore be fast and must not change the window.
         *
         * @param function The function, or an empty function to use the roles of the items alone.
         */
        void setHitTestFunction(const HitTestFunction &function);

        /**
         * @brief Returns the role of a point in the window.
         *
         * @param scenePos The point in window coordinates, in device-independent pixels.
         * @return Caption, Interactive or a system button role. The result is Interactive for a
         *         point outside the window.
         */
        Q_INVOKABLE [[nodiscard]] QWK::WindowChrome::Role roleAt(QPoint scenePos) const;

        /**
         * @brief Returns the button handler of a system button role.
         *
         * @param role The role.
         * @return The function set with setButtonHandler(), or an empty function.
         */
        [[nodiscard]] ButtonHandler buttonHandler(Role role) const;

        /**
         * @brief Sets a function that replaces the default action of a system button role.
         *
         * The function has no effect for a role that is not a system button role. On Windows, an
         * item with the role WindowIcon receives the mouse input as ordinary content while a
         * handler is set, because the system handles the clicks on the window icon otherwise.
         *
         * @param role The system button role.
         * @param handler The function, or an empty function to restore the default action.
         */
        void setButtonHandler(Role role, const ButtonHandler &handler);

    public Q_SLOTS:
        /**
         * @brief Requests the native system menu of the window.
         *
         * The request requires an enabled chrome, a native window and SystemMenu support.
         * On X11 and Wayland the window manager or compositor can decline the request.
         * The systemMenuEnabled setting does not restrict this explicit call.
         *
         * @param globalPos The position of the menu in global device-independent coordinates.
         */
        void showSystemMenu(QPoint globalPos);

        /**
         * @brief Activates a system button as a click on an item with the role does.
         *
         * This explicit call and performDefaultButtonAction() remain available while disabled.
         * The function calls the button handler of the role if one is set and performs the
         * default action otherwise. It emits buttonActivated() if the chrome survives the
         * action. Other roles have no effect. The handler runs synchronously and can destroy
         * the caller's context. Use a queued connection if the calling code requires that
         * context after the activation.
         *
         * @param role The system button role.
         * @param activation The activation, which the default action of WindowIcon distinguishes.
         */
        void activateButton(QWK::WindowChrome::Role role,
                            QWK::WindowChrome::ButtonActivation activation = Click);

        /**
         * @brief Performs the default action of a system button role.
         *
         * The function ignores the button handler, so that a handler can perform the default
         * action in addition to its own. The default actions are described with the roles. The
         * function has no effect for a role that is not a system button role, and if the window
         * does not exist.
         *
         * @param role The system button role.
         * @param activation The activation. A DoubleClick of WindowIcon closes the window, and a
         *        DoubleClick of another role performs the action of a Click.
         */
        void performDefaultButtonAction(QWK::WindowChrome::Role role,
                                        QWK::WindowChrome::ButtonActivation activation = Click);

    Q_SIGNALS:
        /** @brief Emitted after the enabled state has changed. */
        void enabledChanged(bool enabled);

        /** @brief Emitted after the availability of the maximize button has changed. */
        void maximizeButtonEnabledChanged(bool enabled);

        /** @brief Emitted after the requested effect has changed. */
        void effectChanged(QWK::WindowChrome::Effect effect);

        /** @brief Emitted after the applied native effect changes. */
        void activeEffectChanged(QWK::WindowChrome::Effect effect);

        /** @brief Emitted after the tint color of the effect has changed. */
        void effectTintChanged(const QColor &color);

        /** @brief Emitted after the corner radius of the effect has changed. */
        void effectCornerRadiusChanged(qreal radius);

        /** @brief Emitted after the requested window corner preference has changed. */
        void windowCornerPreferenceChanged(QWK::WindowChrome::CornerPreference preference);

        /** @brief Emitted after the color of the window border has changed. */
        void borderColorChanged(const QColor &color);

        /** @brief Emitted after the inactive color of the window border has changed. */
        void inactiveBorderColorChanged(const QColor &color);

        /** @brief Emitted after the width of the drawn window border has changed. */
        void borderWidthChanged(qreal width);

        /** @brief Emitted after the system menu setting has changed. */
        void systemMenuEnabledChanged(bool enabled);

        /** @brief Emitted after the visibility of the native window buttons has changed. */
        void nativeButtonsVisibleChanged(bool visible);

        /**
         * @brief Emitted after a system button has been activated, by its button handler or by
         *        its default action.
         */
        void buttonActivated(QWK::WindowChrome::Role role,
                             QWK::WindowChrome::ButtonActivation activation);

        /** @brief Reports completion of the default StayOnTop action, including direct calls. */
        void stayOnTopToggled();

    protected:
        /**
         * @brief Handles an event of the window chrome.
         *
         * @param event The event.
         * @return The result of the base class.
         */
        bool event(QEvent *event) override;

        /**
         * @brief Constructs the window chrome of a host with its private implementation.
         *
         * @param d The private implementation, which the window chrome owns.
         * @param host The host, which becomes the parent of the window chrome.
         */
        WindowChrome(WindowChromePrivate &d, QObject *host);

        /**
         * @brief Private implementation of the window chrome.
         */
        const std::unique_ptr<WindowChromePrivate> d_ptr;

    private:
        Q_DISABLE_COPY_MOVE(WindowChrome)
    };

}
