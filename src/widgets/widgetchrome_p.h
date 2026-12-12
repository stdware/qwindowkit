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

#include <QtCore/QPointer>

#include <QWKCore/private/windowchrome_p.h>
#include <QWKWidgets/widgetchrome.h>

#include <memory>

namespace QWK {

    class WidgetAreaTracker;

    /**
     * @brief Private implementation of WidgetChrome.
     *
     * The class adapts the host interface of the window chrome to a top-level @c QWidget: the
     * window flags and the window states go through the widget, the cursor is a widget cursor, and
     * the hit test follows the widget tree. The platform components, the safe area handling of
     * macOS and the painted top border of Windows 10, exist while the backend exists.
     */
    class WidgetChromePrivate : public WindowChromePrivate {
        Q_DECLARE_PUBLIC(WidgetChrome)
    public:
        WidgetChromePrivate();
        ~WidgetChromePrivate() override;

        /** @brief Returns the window. */
        [[nodiscard]] QWidget *widget() const;

        [[nodiscard]] QWindow *hostWindow() const override;
        [[nodiscard]] QSize hostSize() const override;
        [[nodiscard]] Qt::WindowFlags hostFlags() const override;
        void setHostFlags(Qt::WindowFlags flags) override;
        void setHostWindowStates(Qt::WindowStates states) override;
        [[nodiscard]] bool isHostBeingDestroyed() const override;
        void watchHost(QObject *watcher) override;
        [[nodiscard]] WindowChrome::Role itemRoleAt(const QPoint &scenePos) const override;
        [[nodiscard]] QRect roleRect(WindowChrome::Role role) const override;
        void releaseMouseGrab() override;
        void backendCreated() override;
        [[nodiscard]] std::unique_ptr<DrawnBorder> createDrawnBorder() override;
        void backendAboutToBeDestroyed() override;

        /**
         * @brief Finds the widget with the role NativeButtonArea again and observes its geometry.
         *
         * The function is called when a role changes and when the layout of the window changes,
         * because the area can be declared, moved and destroyed at any time.
         */
        void updateRoleTracking();

        /** @brief Resolver of WindowChrome::of() for the window of a widget. */
        static HostResolution resolveHost(QWindow *window, bool create);

    private:
        [[nodiscard]] CursorState hostCursor() const override;
        void applyHostCursor(const CursorState &state) override;

        /** @brief Observer of the window, candidate areas and their ancestors. */
        std::unique_ptr<WidgetAreaTracker> m_areaTracker;

        /** @brief Platform component of the backend, or @c nullptr. */
        std::unique_ptr<QObject> m_platformComponent;

        Q_DISABLE_COPY_MOVE(WidgetChromePrivate)
    };

    /**
     * @brief Creates the platform component of the Widgets module for the backend of a window
     *        chrome, or returns @c nullptr if the platform has none.
     *
     * The function is defined in the source of each platform.
     */
    std::unique_ptr<QObject> createWidgetPlatformComponent(WidgetChromePrivate *d);

}
