/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtQml/QJSValue>
#include <QtQml/qqmlregistration.h>

#include <QWKCore/private/chromesettings_p.h>
#include <QWKQuick/quickchrome.h>

#include <memory>

namespace QWK {

    class QuickChromeAttachedPrivate;

    /**
     * @brief Attached object of the QML type @c WindowChrome, attached to an item or a window.
     *
     * The attached object of an item holds the role of the item and registers the item with the
     * window chrome of its window. The window properties forward to the window chrome of the
     * window of the item, or of the window itself. A window property that is set while no window
     * chrome exists is kept and applied when the window chrome is created. The first role or
     * window property that is set creates the window chrome once a window is known. A button
     * handler is a window property as well: it belongs to the window chrome and remains set after
     * the item is destroyed.
     */
    class QuickChromeAttached final : public QObject {
        Q_OBJECT
        Q_DECLARE_PRIVATE(QuickChromeAttached)
        QML_ANONYMOUS

        /** @brief Default dimensions shared with the Widgets title bar. */
        Q_PROPERTY(int titleBarHeight READ titleBarHeight CONSTANT FINAL)
        Q_PROPERTY(int titleButtonWidth READ titleButtonWidth CONSTANT FINAL)
        Q_PROPERTY(int nativeAreaWidth READ nativeAreaWidth CONSTANT FINAL)
        Q_PROPERTY(
            bool usesNativeButtons READ usesNativeButtons NOTIFY usesNativeButtonsChanged FINAL)
        /** @brief Role of the item. The property has no effect on a window. */
        Q_PROPERTY(QWK::WindowChrome::Role role READ role WRITE setRole RESET resetRole NOTIFY
                       roleChanged FINAL)

#define QWK_PROPERTY(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                                       \
    Q_PROPERTY(TYPE NAME READ GET WRITE set##SUFFIX RESET reset##SUFFIX NOTIFY NAME##Changed FINAL)
#define QWK_READONLY(TYPE, NAME, GET) Q_PROPERTY(TYPE NAME READ GET NOTIFY NAME##Changed FINAL)
        QWK_CHROME_PROPERTIES(QWK_PROPERTY, QWK_READONLY)
#undef QWK_READONLY
#undef QWK_PROPERTY

    public:
        /**
         * @brief Constructs the attached object of an item or a window.
         *
         * @param target The item or the window, which becomes the parent of the attached object.
         */
        explicit QuickChromeAttached(QObject *target);
        ~QuickChromeAttached() override;

        /** @brief Returns the item, or @c nullptr if the attached object belongs to a window. */
        [[nodiscard]] QQuickItem *item() const;

        /** @brief Returns the window chrome that the attached object forwards to, or @c nullptr. */
        [[nodiscard]] QuickChrome *chrome() const;

        [[nodiscard]] WindowChrome::Role role() const;
        void setRole(WindowChrome::Role role);
        void resetRole();

#define QWK_GETTER(TYPE, NAME, GET) [[nodiscard]] TYPE GET() const;
#define QWK_ACCESSORS(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                                      \
    QWK_GETTER(TYPE, NAME, GET)                                                                    \
    void set##SUFFIX(SettingArgument<TYPE> value);                                                 \
    void reset##SUFFIX();
        QWK_CHROME_PROPERTIES(QWK_ACCESSORS, QWK_GETTER)
#undef QWK_ACCESSORS
#undef QWK_GETTER

        [[nodiscard]] int titleBarHeight() const;
        [[nodiscard]] int titleButtonWidth() const;
        [[nodiscard]] int nativeAreaWidth() const;

        Q_INVOKABLE [[nodiscard]] QList<int> titleButtonRoles() const;
        /** @brief Returns whether the native buttons replace the title bar buttons. */
        [[nodiscard]] bool usesNativeButtons() const;
        Q_INVOKABLE [[nodiscard]] QString buttonObjectName(QWK::WindowChrome::Role role) const;
        Q_INVOKABLE [[nodiscard]] QString buttonAccessibleName(QWK::WindowChrome::Role role,
                                                               bool checked) const;
        Q_INVOKABLE [[nodiscard]] bool isButtonChecked(QWK::WindowChrome::Role role, bool maximized,
                                                       bool fullScreen, bool stayOnTop) const;
        Q_INVOKABLE [[nodiscard]] bool isButtonEnabled(QWK::WindowChrome::Role role,
                                                       bool chromeEnabled,
                                                       bool maximizeEnabled) const;
        Q_INVOKABLE [[nodiscard]] bool isButtonVisible(QWK::WindowChrome::Role role, int flags,
                                                       bool stayOnTop, bool fullScreen) const;

        /** @brief Returns whether the window flags include the specified button. */
        Q_INVOKABLE [[nodiscard]] bool hasButtonHint(int flags, int hint) const;

        /** @brief Returns WindowChrome::isEffectSupported() for QML. */
        Q_INVOKABLE [[nodiscard]] bool isEffectSupported(QWK::WindowChrome::Effect effect) const;

        /** @brief Returns WindowChrome::isFeatureSupported() for QML. */
        Q_INVOKABLE [[nodiscard]] bool isFeatureSupported(QWK::WindowChrome::Feature feature) const;

        /** @brief Calls WindowChrome::showSystemMenu() of the window, if a window chrome exists. */
        Q_INVOKABLE void showSystemMenu(QPoint globalPos);

        /** @brief Queues an input click for the current native window, if attached. */
        Q_INVOKABLE void queueButtonClick(QWK::WindowChrome::Role role);

        /**
         * @brief Calls WindowChrome::activateButton() of the window, if a window chrome exists.
         */
        Q_INVOKABLE void
            activateButton(QWK::WindowChrome::Role role,
                           QWK::WindowChrome::ButtonActivation activation = WindowChrome::Click);

        /**
         * @brief Calls WindowChrome::performDefaultButtonAction() of the window, if a window
         *        chrome exists.
         */
        Q_INVOKABLE void performDefaultButtonAction(
            QWK::WindowChrome::Role role,
            QWK::WindowChrome::ButtonActivation activation = WindowChrome::Click);

        /**
         * @brief Sets a JavaScript function as WindowChrome::setButtonHandler() of the window.
         *
         * The function receives the activation as a number. @c null and @c undefined restore the
         * default action, and another value that is not callable is rejected with a warning. The
         * function is called only while its engine exists.
         */
        Q_INVOKABLE void setButtonHandler(QWK::WindowChrome::Role role, const QJSValue &handler);

    Q_SIGNALS:
        void roleChanged();
        void usesNativeButtonsChanged();
#define QWK_SIGNAL(TYPE, NAME, ...) void NAME##Changed();
        QWK_CHROME_PROPERTIES(QWK_SIGNAL, QWK_SIGNAL)
#undef QWK_SIGNAL

        /** @brief Forwards WindowChrome::stayOnTopToggled() of the window. */
        void stayOnTopToggled();

        /** @brief Forwards WindowChrome::buttonActivated() of the window. */
        void buttonActivated(QWK::WindowChrome::Role role,
                             QWK::WindowChrome::ButtonActivation activation);

    private:
        const std::unique_ptr<QuickChromeAttachedPrivate> d_ptr;
        Q_DISABLE_COPY_MOVE(QuickChromeAttached)
    };

    /**
     * @brief QML type @c WindowChrome, which provides the enumerations of WindowChrome and the
     *        attached properties.
     *
     * The type derives from QuickChrome only for its enumerations and is never instantiated. Qt
     * Qml supports attached properties only on the class that declares them, therefore the type is
     * a separate class instead of a foreign declaration of QuickChrome.
     */
    class QuickChromeQmlType final : public QuickChrome {
        Q_OBJECT
        QML_NAMED_ELEMENT(WindowChrome)
        QML_UNCREATABLE("WindowChrome is available only as an attached type.")
        QML_ATTACHED(QWK::QuickChromeAttached)
    public:
        /** @brief Creates the attached object of an item or a window. */
        static QuickChromeAttached *qmlAttachedProperties(QObject *object);

        ~QuickChromeQmlType() override;

    private:
        QuickChromeQmlType() = delete;
        Q_DISABLE_COPY_MOVE(QuickChromeQmlType)
    };

}
