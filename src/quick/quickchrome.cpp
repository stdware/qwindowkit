/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickchrome.h"
#include "quickchrome_p.h"

#include <QtQml/QQmlEngine>
#include "quickhittest_p.h"
#include <QWKCore/private/platformbackend_p.h>

#include <optional>

#include "quickareatracker_p.h"
#include "quickchromeattached_p_p.h"
#include "quickdrawnborder_p.h"

namespace QWK {

    QuickRoleRegistry::QuickRoleRegistry(QuickChromePrivate *owner) : m_owner(owner) {
    }
    QuickRoleRegistry::~QuickRoleRegistry() = default;
    void QuickRoleRegistry::stopTracking() {
        m_areaTrackers.clear();
    }
    QuickChromePrivate::QuickChromePrivate() : m_roles(std::make_unique<QuickRoleRegistry>(this)) {
    }
    QuickChromePrivate::~QuickChromePrivate() = default;

    QQuickWindow *QuickChromePrivate::quickWindow() const {
        return static_cast<QQuickWindow *>(host());
    }

    void QuickChromePrivate::watchHost([[maybe_unused]] QObject *watcher) {
        attachment.observeMouseBeforeWindowFilters(quickWindow());
    }

    WindowChrome::Role QuickChromePrivate::itemRoleAt(const QPoint &scenePos) const {
        return quickHitTest(quickWindow(), m_roles->items(), scenePos);
    }
    QRect QuickChromePrivate::roleRect(WindowChrome::Role role) const {
        return m_roles->roleRect(role);
    }
    QRect QuickRoleRegistry::roleRect(WindowChrome::Role role) const {
        const QQuickWindow *window = m_owner->quickWindow();
        for (const auto &attached : m_items) {
            if (!attached || attached->role() != role)
                continue;
            const auto item = attached->item();

            if (const auto rect = QuickAreaTracker::itemRect(item, window))
                return *rect;
        }
        return {};
    }

    void QuickChromePrivate::backendCreated() {
        m_roles->updateAreaTracking();
        m_platformComponent = createQuickPlatformComponent(this);
    }

    std::unique_ptr<DrawnBorder> QuickChromePrivate::createDrawnBorder() {
        return std::make_unique<QuickDrawnBorder>(this);
    }

    void QuickChromePrivate::backendAboutToBeDestroyed() {
        m_platformComponent.reset();
        m_roles->stopTracking();
    }

    void QuickRoleRegistry::registerItem(QuickChromeAttached *attached) {
        if (!m_items.contains(attached))
            m_items.append(attached);
        updateAreaTracking();
    }

    void QuickRoleRegistry::unregisterItem(QuickChromeAttached *attached) {
        m_items.removeAll(attached);
        updateAreaTracking();
    }

    void QuickRoleRegistry::updateAreaTracking() {
        m_items.removeAll(nullptr);
        m_areaTrackers.clear();
        if (!m_owner->backend() || m_owner->isHostBeingDestroyed() ||
            !m_owner->supports(WindowChrome::NativeButtons))
            return;
        // A hidden candidate can become the first visible area without moving any other item.
        for (const auto &attached : std::as_const(m_items)) {
            if (!attached || attached->role() != WindowChrome::NativeButtonArea ||
                !attached->item() || attached->item()->window() != m_owner->quickWindow())
                continue;
            auto tracker = std::make_unique<QuickAreaTracker>(attached->item());
            QObject::connect(tracker.get(), &QuickAreaTracker::changed, m_owner->publicObject(),
                             [this] { m_owner->notifyRoleGeometryChanged(); });
            m_areaTrackers.push_back(std::move(tracker));
        }
        m_owner->notifyRoleGeometryChanged();
    }

    WindowChromePrivate::HostResolution QuickChromePrivate::resolveHost(QWindow *window,
                                                                        bool create) {
        const auto quickWindow = qobject_cast<QQuickWindow *>(window);
        if (!quickWindow)
            return std::nullopt;
        return create ? QuickChrome::of(quickWindow) : QuickChrome::find(quickWindow);
    }

    /** @brief Registers the resolver of the Quick module when the library is loaded. */
    static void registerQuickHostResolver() {
        WindowChromePrivate::registerHostResolver(QuickChromePrivate::resolveHost);
    }
    Q_CONSTRUCTOR_FUNCTION(registerQuickHostResolver)

#ifndef Q_OS_WINDOWS
    std::unique_ptr<QObject> createQuickPlatformComponent([[maybe_unused]] QuickChromePrivate *d) {
        return {};
    }
#endif

    QuickChrome::QuickChrome(QuickChromePrivate &d, QQuickWindow *window)
        : WindowChrome(d, window) {
    }

    QuickChrome::~QuickChrome() = default;

    bool QuickChrome::event(QEvent *event) {
        return WindowChrome::event(event);
    }

    QuickChrome *QuickChrome::of(QQuickWindow *window) {
        if (!window)
            return nullptr;
        if (const auto chrome = find(window))
            return chrome;
        return WindowChromePrivate::initialize(new QuickChrome(*new QuickChromePrivate(), window),
                                               QuickChromeAttachedPrivate::chromeCreated);
    }

    QuickChrome *QuickChrome::find(const QQuickWindow *window) {
        return WindowChromePrivate::findChildChrome<QuickChrome>(window);
    }

    [[nodiscard]] static QuickChromeAttached *attachedChrome(const QQuickItem *item, bool create) {
        return item ? qobject_cast<QuickChromeAttached *>(
                          qmlAttachedPropertiesObject<QuickChromeQmlType>(item, create))
                    : nullptr;
    }

    WindowChrome::Role QuickChrome::role(const QQuickItem *item) {
        const auto attached = attachedChrome(item, false);
        return attached ? attached->role() : NoRole;
    }

    void QuickChrome::setRole(QQuickItem *item, Role role) {
        if (role == NoRole)
            return resetRole(item);
        if (auto attached = attachedChrome(item, true))
            attached->setRole(role);
    }

    void QuickChrome::resetRole(QQuickItem *item) {
        if (auto attached = attachedChrome(item, false))
            attached->resetRole();
    }

    QQuickWindow *QuickChrome::quickWindow() const {
        Q_D(const QuickChrome);
        return d->quickWindow();
    }

}
