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

#include <QtCore/QList>
#include <QtCore/QPointer>

#include <QWKCore/private/windowchrome_p.h>
#include <QWKQuick/quickchrome.h>

#include <memory>
#include <vector>

namespace QWK {

    class QuickAreaTracker;
    class QuickChromeAttached;

    /** @brief Registration order and geometry observers of the role-bearing items. */
    class QuickRoleRegistry final {
    public:
        explicit QuickRoleRegistry(QuickChromePrivate *owner);
        ~QuickRoleRegistry();
        void registerItem(QuickChromeAttached *attached);
        void unregisterItem(QuickChromeAttached *attached);
        void updateAreaTracking();
        void stopTracking();
        [[nodiscard]] const auto &items() const {
            return m_items;
        }
        [[nodiscard]] QRect roleRect(WindowChrome::Role role) const;

    private:
        QuickChromePrivate *const m_owner;
        QList<QPointer<QuickChromeAttached>> m_items;
        std::vector<std::unique_ptr<QuickAreaTracker>> m_areaTrackers;
        Q_DISABLE_COPY_MOVE(QuickRoleRegistry)
    };

    /**
     * @brief Private implementation of QuickChrome.
     *
     * The attached objects of the items with a role register themselves with the window chrome
     * of their window. The window chrome tracks the scene geometry and visibility of every
     * candidate for NativeButtonArea. The painted top
     * border of Windows 10 exists while the backend exists.
     */
    class QuickChromePrivate : public WindowChromePrivate {
        Q_DECLARE_PUBLIC(QuickChrome)
    public:
        QuickChromePrivate();
        ~QuickChromePrivate() override;

        /** @brief Returns the private implementation of a window chrome. */
        [[nodiscard]] static QuickChromePrivate *get(QuickChrome *chrome) {
            return chrome->d_func();
        }

        /** @brief Returns the window. */
        [[nodiscard]] QQuickWindow *quickWindow() const;

        void watchHost(QObject *watcher) override;
        [[nodiscard]] WindowChrome::Role itemRoleAt(const QPoint &scenePos) const override;
        [[nodiscard]] QRect roleRect(WindowChrome::Role role) const override;
        void backendCreated() override;
        [[nodiscard]] std::unique_ptr<DrawnBorder> createDrawnBorder() override;
        void backendAboutToBeDestroyed() override;

        QuickRoleRegistry &roles() {
            return *m_roles;
        }
        /** @brief Resolver of WindowChrome::of() for a @c QQuickWindow. */
        static HostResolution resolveHost(QWindow *window, bool create);

    private:
        std::unique_ptr<QuickRoleRegistry> m_roles;
        /** @brief Platform component of the backend, or @c nullptr. */
        std::unique_ptr<QObject> m_platformComponent;

        Q_DISABLE_COPY_MOVE(QuickChromePrivate)
    };

    /**
     * @brief Creates the platform component of the Quick module for the backend of a window
     *        chrome, or returns @c nullptr if the platform has none.
     */
    std::unique_ptr<QObject> createQuickPlatformComponent(QuickChromePrivate *d);

}
