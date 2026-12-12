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

#include <QtGui/QMouseEvent>

#include <memory>
#include <optional>

#include <QWKCore/windowchrome.h>

namespace QWK {

    class ButtonInput;

    /**
     * @brief Event filter of one window chrome on its host and on the current window.
     *
     * The private class of the window chrome is not a @c QObject, therefore this object receives
     * the events. It converges the state of the window chrome on the events that change the
     * native window, adds the required window flags before the window is shown, and forwards the
     * events of the current window to the shared event filters of the backend. The mouse events
     * that these filters do not consume are passed on to the recognition of the system buttons.
     */
    class WindowChromeWatcher final : public QObject {
        Q_OBJECT
    public:
        explicit WindowChromeWatcher(WindowChromePrivate *owner);
        ~WindowChromeWatcher() override;

        void observeMouseBeforeWindowFilters(QWindow *window);
        bool dispatch(QObject *obj, QEvent *event);
        [[nodiscard]] WindowChrome::Role mouseRole(const QMouseEvent *event) const;
        void setInputEnabled(bool enabled);
        void queueButtonClick(WindowChrome::Role role);

    private:
        struct Hit final {
            const QEvent *event;
            std::optional<WindowChrome::Role> role = std::nullopt;
        };
        std::unique_ptr<ButtonInput> m_buttonInput;
        Hit *m_hit = nullptr;

    protected:
        bool eventFilter(QObject *obj, QEvent *event) override;

    private:
        WindowChromePrivate *const m_owner;
        QObject *m_mouseTarget = nullptr; // Identity only. The window can die before the watcher.

        Q_DISABLE_COPY_MOVE(WindowChromeWatcher)
    };

}
