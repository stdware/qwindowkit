/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QHash>
#include <QtCore/QPointer>

#include <QWKWidgets/titlebar.h>

QT_BEGIN_NAMESPACE
class QHBoxLayout;
QT_END_NAMESPACE

namespace QWK {

    class SystemButton;
    class TitleBarWindowBinding;
    class WindowChrome;

    /**
     * @brief Private implementation of TitleBar.
     */
    class TitleBarPrivate {
        Q_DECLARE_PUBLIC(TitleBar)
    public:
        TitleBarPrivate();
        virtual ~TitleBarPrivate();

        /** @brief Creates the child widgets and declares their roles. */
        void init();

        /** @brief Observes the current window of the title bar, which can change. */
        void watchWindow();

        /** @brief Shows the title and the icon of the window. */
        void updateTitle();

        /** @brief Updates the visibility of the buttons from the window flags and the chrome. */
        void updateButtons();

        /** @brief Updates an optional button and emits its notification after a change. */
        void setButtonVisible(bool &setting, bool visible, void (TitleBar::*changed)(bool));

        /** @brief Updates button glyphs, accessible names and the stay-on-top toggle. */
        void updateButtonStates();

        /**
         * @brief Activates the role of a clicked system button unless a mouse click produced the
         *        signal.
         *
         * The window chrome activates the role on a mouse click itself. A click without a mouse
         * release, which @c QAbstractButton::click(), the keyboard and the accessibility press
         * action produce, reaches the window chrome only through this function.
         */
        void buttonClicked(SystemButton *button);

    protected:
        TitleBar *q_ptr = nullptr;

    private:
        QHBoxLayout *layout = nullptr;
        QWidget *nativeArea = nullptr;
        QLabel *titleLabel = nullptr;
        QHash<WindowChrome::Role, SystemButton *> buttons;
        QPointer<QWidget> menuWidget;
        quint64 menuRevision = 0;
        qint64 windowIconKey = 0;
        // Reports the destruction of the menu widget through menuWidgetChanged().
        QMetaObject::Connection menuWidgetDestroyed;
        bool stayOnTopButtonVisible = false;
        bool fullScreenButtonVisible = false;

        std::unique_ptr<TitleBarWindowBinding> binding;

        Q_DISABLE_COPY_MOVE(TitleBarPrivate)
    };

}
