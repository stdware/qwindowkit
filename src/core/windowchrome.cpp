/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "windowchrome.h"
#include "windowchrome_p.h"

#include <QtCore/QGlobalStatic>
#include <QtCore/QList>
#include <QtCore/QMetaEnum>
#include <QtCore/private/qobject_p.h>

#include <utility>

#include "backendregistry_p.h"
#include "drawnborder_p.h"
#include "platformbackend_p.h"

namespace QWK {

    /**
     * @brief Resolvers of the modules, which map a window to the window chrome of its host.
     *
     * The modules register their resolvers when their libraries are loaded.
     */
    Q_GLOBAL_STATIC_WITH_ARGS(QList<WindowChromePrivate::HostResolver>, hostResolvers, ())

    /*
     * Q_ENUM provides the metatypes at compile time, but QMetaType::fromName() finds an enumeration
     * only after its registration, and a queued connection by signature, such as one made with
     * SIGNAL() and SLOT(), resolves its argument types by name. Without the registration, such a
     * connection to buttonActivated() fails with "Cannot queue arguments". The former explicit
     * list omitted CornerPreference and made name resolution depend on prior use of the type.
     */
    static void registerMetaTypes() {
        const auto &meta = WindowChrome::staticMetaObject;
        for (int index = meta.enumeratorOffset(); index < meta.enumeratorCount(); ++index)
            meta.enumerator(index).metaType().registerType();
    }
    Q_CONSTRUCTOR_FUNCTION(registerMetaTypes)

    bool WindowChromePrivate::supports(WindowChrome::Feature feature) const {
        return backend() && backend()->supports(feature);
    }

    WindowChromePrivate::WindowChromePrivate() = default;

    WindowChromePrivate::~WindowChromePrivate() = default;

    void WindowChromePrivate::init() {
        attachment.start();
    }
    void WindowChromePrivate::shutdown() {
        attachment.shutdown();
    }
    QObject *WindowChromePrivate::host() const {
        return q_ptr->parent();
    }

    QWindow *WindowChromePrivate::hostWindow() const {
        return static_cast<QWindow *>(host());
    }

    QSize WindowChromePrivate::hostSize() const {
        return hostWindow()->size();
    }

    Qt::WindowFlags WindowChromePrivate::hostFlags() const {
        return hostWindow()->flags();
    }

    void WindowChromePrivate::setHostFlags(Qt::WindowFlags flags) {
        hostWindow()->setFlags(flags);
    }

    void WindowChromePrivate::setHostWindowStates(Qt::WindowStates states) {
        if (window())
            window()->setWindowStates(states);
    }

    bool WindowChromePrivate::isHostBeingDestroyed() const {
        return QObjectPrivate::get(host())->wasDeleted;
    }

    void WindowChromePrivate::watchHost([[maybe_unused]] QObject *watcher) {
    }

    WindowChrome::Role
        WindowChromePrivate::itemRoleAt([[maybe_unused]] const QPoint &scenePos) const {
        return WindowChrome::NoRole;
    }

    QRect WindowChromePrivate::roleRect([[maybe_unused]] WindowChrome::Role role) const {
        return {};
    }

    WindowChromePrivate::CursorState WindowChromePrivate::hostCursor() const {
        return {window()->cursor()};
    }

    void WindowChromePrivate::applyHostCursor(const CursorState &state) {
        if (window())
            window()->setCursor(state.cursor);
    }

    void WindowChromePrivate::setHostCursor(Qt::CursorShape shape) {
        if (!window())
            return;
        if (!m_savedCursor)
            m_savedCursor = hostCursor();
        applyHostCursor({QCursor(shape)});
    }

    void WindowChromePrivate::restoreHostCursor() {
        // Cursor changes can reenter the chrome or destroy it. Release ownership first.
        if (const auto saved = std::exchange(m_savedCursor, std::nullopt))
            applyHostCursor(*saved);
    }

    void WindowChromePrivate::releaseMouseGrab() {
    }

    void WindowChromePrivate::backendCreated() {
    }

    std::unique_ptr<DrawnBorder> WindowChromePrivate::createDrawnBorder() {
        return {};
    }

    void WindowChromePrivate::backendAboutToBeDestroyed() {
    }

    WindowChrome::Role WindowChromePrivate::roleAt(const QPoint &scenePos) const {
        // Widget bounds also apply to custom hit tests before native window creation.
        if (!QRect(QPoint(), hostSize()).contains(scenePos))
            return WindowChrome::Interactive;
        if (m_hitTestFunction) {
            const QPointer<WindowChrome> guard(q_ptr);
            const auto hitTest = m_hitTestFunction;
            const auto role = hitTest(scenePos);
            if (!guard)
                return WindowChrome::Interactive;
            if (isHitTestRole(role))
                return role;
        }
        const auto role = itemRoleAt(scenePos);
        return isHitTestRole(role) ? role : WindowChrome::Interactive;
    }

    [[nodiscard]] static bool hasFixedDimension(const QWindow *window, Qt::Orientation dimension) {
        if (!window)
            return false;
        if (window->flags() & Qt::MSWindowsFixedSizeDialogHint)
            return true;
        return dimension == Qt::Horizontal ? window->minimumWidth() == window->maximumWidth()
                                           : window->minimumHeight() == window->maximumHeight();
    }

    bool WindowChromePrivate::isHostWidthFixed() const {
        return hasFixedDimension(window(), Qt::Horizontal);
    }

    bool WindowChromePrivate::isHostHeightFixed() const {
        return hasFixedDimension(window(), Qt::Vertical);
    }

    bool WindowChromePrivate::isHostSizeFixed() const {
        return isHostWidthFixed() && isHostHeightFixed();
    }

    void WindowChromePrivate::setActiveEffect(WindowChrome::Effect effect) {
        if (m_activeEffect == effect)
            return;
        m_activeEffect = effect;
        Q_Q(WindowChrome);
        Q_EMIT q->activeEffectChanged(effect);
    }

    void WindowChromePrivate::updateSettings(const ChromeSettings &settings) {
        const auto fields = m_settings.differences(settings);
        if (!fields)
            return;
        Q_Q(WindowChrome);
        const QPointer<WindowChrome> guard(q);
        m_settings = settings;

        if (fields & ChromeSettings::EnabledField) {
            attachment.sync();
        } else if (backend() && backend()->windowId()) {
            /*
             * The backend receives the snapshot by value, because a native callback can replace
             * the settings during the call.
             */
            const ChromeSettings applied = m_settings;
            backend()->applySettings(applied, fields);
        }
        if (!guard)
            return;

        // The signals report the stored values, which a reentrant change can have replaced.
#define QWK_NOTIFY(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                                         \
    if (guard && (fields & ChromeSettings::SUFFIX##Field))                                         \
        Q_EMIT q->NAME##Changed(m_settings.GET());
        QWK_CHROME_SETTINGS(QWK_NOTIFY)
#undef QWK_NOTIFY
    }

    void WindowChromePrivate::notifyRoleGeometryChanged() {
        if (backend() && backend()->windowId())
            Q_EMIT backend()->nativeButtonAreaChanged();
    }

    void WindowChromePrivate::registerHostResolver(HostResolver resolver) {
        if (!hostResolvers->contains(resolver))
            hostResolvers->append(resolver);
    }

    WindowChrome::WindowChrome(WindowChromePrivate &d, QObject *host) : QObject(host), d_ptr(&d) {
        d.q_ptr = this;
    }

    WindowChrome::~WindowChrome() {
        Q_D(WindowChrome);
        d->shutdown();
    }

    bool WindowChrome::event(QEvent *event) {
        return QObject::event(event);
    }

    [[nodiscard]] WindowChrome *WindowChromePrivate::resolveChrome(QWindow *window, bool create) {
        if (!window || (create && window->parent()))
            return nullptr;
        for (const auto resolver : std::as_const(*hostResolvers)) {
            if (const auto result = resolver(window, create))
                return *result;
        }
        const auto existing = findChildChrome<WindowChrome>(window);
        if (existing || !create)
            return existing;
        return initialize(new WindowChrome(*new WindowChromePrivate(), window));
    }

    WindowChrome *WindowChrome::of(QWindow *window) {
        return WindowChromePrivate::resolveChrome(window, true);
    }

    WindowChrome *WindowChrome::find(const QWindow *window) {
        return WindowChromePrivate::resolveChrome(const_cast<QWindow *>(window), false);
    }

    bool WindowChrome::isEffectSupported(Effect effect) {
        return effect == NoEffect || BackendRegistry::select().isEffectSupported(effect);
    }

    bool WindowChrome::isFeatureSupported(Feature feature) {
        return BackendRegistry::select().isFeatureSupported(feature);
    }

    QWindow *WindowChrome::window() const {
        Q_D(const WindowChrome);
        return d->window();
    }

#define QWK_ACCESSORS(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                                      \
    TYPE WindowChrome::GET() const {                                                               \
        Q_D(const WindowChrome);                                                                   \
        return d->m_settings.GET();                                                                \
    }                                                                                              \
    void WindowChrome::set##SUFFIX(SettingArgument<TYPE> value) {                                  \
        Q_D(WindowChrome);                                                                         \
        auto settings = d->m_settings;                                                             \
        settings.set##SUFFIX(value);                                                               \
        d->updateSettings(settings);                                                               \
    }                                                                                              \
    void WindowChrome::reset##SUFFIX() {                                                           \
        set##SUFFIX(INITIAL);                                                                      \
    }
    QWK_CHROME_SETTINGS(QWK_ACCESSORS)
#undef QWK_ACCESSORS

    bool WindowChrome::isMaximizeButtonEnabled() const {
        Q_D(const WindowChrome);
        return d->buttons.maximizeEnabled();
    }

    WindowChrome::Effect WindowChrome::activeEffect() const {
        Q_D(const WindowChrome);
        return d->m_activeEffect;
    }

    WindowChrome::HitTestFunction WindowChrome::hitTestFunction() const {
        Q_D(const WindowChrome);
        return d->m_hitTestFunction;
    }

    void WindowChrome::setHitTestFunction(const HitTestFunction &function) {
        Q_D(WindowChrome);
        d->m_hitTestFunction = function;
    }

    WindowChrome::Role WindowChrome::roleAt(QPoint scenePos) const {
        Q_D(const WindowChrome);
        return d->roleAt(scenePos);
    }

    WindowChrome::ButtonHandler WindowChrome::buttonHandler(Role role) const {
        Q_D(const WindowChrome);
        return d->buttons.handler(role);
    }

    void WindowChrome::showSystemMenu(QPoint globalPos) {
        Q_D(WindowChrome);
        if (isEnabled() && d->supports(SystemMenu) && d->backend()->windowId())
            d->backend()->showSystemMenu(globalPos);
    }

    void WindowChrome::setButtonHandler(Role role, const ButtonHandler &handler) {
        Q_D(WindowChrome);
        d->buttons.setHandler(role, handler);
    }
    void WindowChrome::activateButton(Role role, ButtonActivation activation) {
        Q_D(WindowChrome);
        d->buttons.activate(role, activation);
    }
    void WindowChrome::performDefaultButtonAction(Role role, ButtonActivation activation) {
        Q_D(WindowChrome);
        d->buttons.performDefault(role, activation);
    }

}
