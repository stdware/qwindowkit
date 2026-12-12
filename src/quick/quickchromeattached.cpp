/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickchromeattached_p.h"
#include "quickchromeattached_p_p.h"

#include <QtQml/QJSEngine>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlInfo>

#include <QWKCore/private/titlebarbutton_p.h>

#include "quickchrome_p.h"

namespace QWK {

    /**
     * @brief Child object of a window that lists the attached objects whose target is in the
     *        window, so that a window chrome created later reaches them.
     *
     * The list belongs to the window instead of the process, and it is destroyed together with
     * the window.
     */
    class QuickChromeAttachedRegistry final : public QObject {
        Q_OBJECT
    public:
        explicit QuickChromeAttachedRegistry(QQuickWindow *window) : QObject(window) {
        }

        ~QuickChromeAttachedRegistry() override;

        /**
         * @brief Returns the registry of a window, which the function creates if @a create is
         *        set, or @c nullptr if the window has none or is @c nullptr.
         */
        [[nodiscard]] static QuickChromeAttachedRegistry *of(QQuickWindow *window, bool create) {
            if (!window)
                return nullptr;
            auto registry = window->findChild<QuickChromeAttachedRegistry *>(
                QString(), Qt::FindDirectChildrenOnly);
            if (!registry && create)
                registry = new QuickChromeAttachedRegistry(window);
            return registry;
        }

        QList<QPointer<QuickChromeAttached>> attachedObjects;

    private:
        Q_DISABLE_COPY_MOVE(QuickChromeAttachedRegistry)
    };

    QuickChromeAttachedRegistry::~QuickChromeAttachedRegistry() = default;

    /** @brief JavaScript callback conversion with engine lifetime tracking. */
    class QuickButtonHandlerAdapter final {
    public:
        QuickButtonHandlerAdapter() = delete;
        static WindowChrome::ButtonHandler adapt(const QJSValue &function,
                                                 const QuickChromeAttached *source) {
            if (!function.isCallable())
                return {};
            const QPointer<QJSEngine> engine = qjsEngine(source->parent());
            const QPointer<const QuickChromeAttached> self(source);
            return [function, engine, self](WindowChrome::ButtonActivation activation) {
                if (!engine)
                    return;
                QJSValue callable = function;
                const QJSValue result = callable.call({QJSValue(int(activation))});
                if (result.isError() && self)
                    qmlWarning(self) << result.toString();
            };
        }
    };

    template <class Current>
    void QuickPendingProperties::apply(QuickChrome *chrome, QuickChromeAttached *source,
                                       const Current &current) {
        /*
         * A setter can synchronously rebind the item. Taking the entire batch first discarded
         * the remaining writes. Consume each entry before its callback can start another replay.
         */
#define QWK_REPLAY(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                                         \
    if (fields.testFlag(ChromeSettings::SUFFIX##Field)) {                                          \
        fields.setFlag(ChromeSettings::SUFFIX##Field, false);                                      \
        const auto value = values.GET();                                                           \
        values.reset##SUFFIX();                                                                    \
        chrome->set##SUFFIX(value);                                                                \
        if (!current())                                                                            \
            return;                                                                                \
    }
        QWK_CHROME_SETTINGS(QWK_REPLAY)
#undef QWK_REPLAY
        while (!handlers.isEmpty()) {
            const auto role = handlers.cbegin().key();
            const auto function = handlers.take(role);
            chrome->setButtonHandler(role, QuickButtonHandlerAdapter::adapt(function, source));
            if (!current())
                return;
        }
    }

    QuickChromeBinding::QuickChromeBinding(QuickChromeAttachedPrivate *owner) : m_owner(owner) {
    }

    QuickChromeAttachedPrivate::QuickChromeAttachedPrivate(QuickChromeAttached *q, QObject *target)
        : q_ptr(q), target(target), item(qobject_cast<QQuickItem *>(target)) {
    }

    QuickChromeAttachedPrivate::~QuickChromeAttachedPrivate() = default;

    QuickChromeAttached::QuickChromeAttached(QObject *target)
        : QObject(target), d_ptr(std::make_unique<QuickChromeAttachedPrivate>(this, target)) {
        Q_D(QuickChromeAttached);
        connect(this, &QuickChromeAttached::enabledChanged, this,
                &QuickChromeAttached::usesNativeButtonsChanged);
        connect(this, &QuickChromeAttached::nativeButtonsVisibleChanged, this,
                &QuickChromeAttached::usesNativeButtonsChanged);
        if (d->item)
            connect(d->item, &QQuickItem::windowChanged, this, [d] { d->binding.updateWindow(); });
        d->binding.updateWindow();
    }

    QuickChromeAttached::~QuickChromeAttached() = default;

    QQuickItem *QuickChromeAttached::item() const {
        Q_D(const QuickChromeAttached);
        return d->item;
    }

    QuickChrome *QuickChromeAttached::chrome() const {
        Q_D(const QuickChromeAttached);
        return d->binding.chrome();
    }

    void QuickChromeBinding::disconnectChrome() {
        for (const auto &connection : std::as_const(m_chromeConnections))
            QObject::disconnect(connection);
        m_chromeConnections.clear();
    }

    void QuickChromeBinding::leaveWindow() {
        if (const auto registry = QuickChromeAttachedRegistry::of(m_window, false))
            registry->attachedObjects.removeOne(m_owner->q_ptr);
    }

    QuickChromeBinding::~QuickChromeBinding() {
        disconnectChrome();
        leaveWindow();
        if (m_chrome)
            QuickChromePrivate::get(m_chrome)->roles().unregisterItem(m_owner->q_ptr);
    }

    QQuickWindow *QuickChromeBinding::targetWindow() const {
        if (m_owner->item)
            return m_owner->item->window();
        return qobject_cast<QQuickWindow *>(m_owner->target);
    }

    void QuickChromeBinding::updateWindow() {
        const auto window = targetWindow();
        if (window == m_window && (m_chrome || !window))
            return;
        if (window != m_window) {
            leaveWindow();
            m_window = window;
            if (window)
                QuickChromeAttachedRegistry::of(window, true)
                    ->attachedObjects.append(m_owner->q_ptr);
        }
        QuickChrome *chrome = QuickChrome::find(window);
        const QPointer<QuickChromeAttached> self(m_owner->q_ptr);
        if (chrome != m_chrome)
            connectChrome(chrome);
        if (self)
            ensureChrome();
    }

    void QuickChromeBinding::ensureChrome() {
        if (m_chrome || !m_window)
            return;
        if (m_owner->item && m_owner->role == WindowChrome::NoRole && m_owner->pending.empty()) {
            return;
        }
        // QuickChrome::of() connects this object through chromeCreated() if it creates a chrome.
        const QPointer<QuickChromeAttached> self(m_owner->q_ptr);
        const auto chrome = QuickChrome::of(m_window);
        if (self && chrome && chrome->quickWindow() == m_window && chrome != m_chrome)
            connectChrome(chrome);
    }

    void QuickChromeAttachedPrivate::chromeCreated(QuickChrome *chrome) {
        const QPointer<QuickChrome> guard(chrome);
        const auto window = chrome->quickWindow();
        const auto registry = QuickChromeAttachedRegistry::of(window, false);
        if (!registry)
            return;
        // A connection applies kept values and emits signals, whose slots can change the list.
        const auto attachedObjects = registry->attachedObjects;
        for (const auto &attached : attachedObjects) {
            if (!guard) [[unlikely]]
                return;
            if (!attached)
                continue;
            auto &binding = attached->d_func()->binding;
            if (binding.m_window == window && binding.m_chrome != chrome)
                binding.connectChrome(chrome);
        }
    }

    void QuickChromeBinding::chromeDestroyed() {
        ++revision;
        m_chromeConnections.clear();
        m_owner->emitWindowPropertiesChanged();
    }

    void QuickChromeBinding::connectChrome(QuickChrome *chrome) {
        const auto owner = m_owner->q_ptr;
        const QPointer<QuickChromeAttached> self(owner);
        const auto binding = ++revision;
        const auto current = [this, self, chrome, binding] {
            return self && revision == binding && m_chrome == chrome;
        };
        if (m_chrome) {
            const QPointer<QuickChrome> next(chrome);
            const auto previous = m_chrome;
            QuickChromePrivate::get(m_chrome)->roles().unregisterItem(owner);
            if (!self || revision != binding || m_chrome != previous || (chrome && !next))
                [[unlikely]]
                return;
        }
        disconnectChrome();
        m_chrome = chrome;
        if (chrome) {
            m_chromeConnections = {
#define QWK_CONNECT(TYPE, NAME, ...)                                                               \
    QObject::connect(chrome, &WindowChrome::NAME##Changed, owner,                                  \
                     &QuickChromeAttached::NAME##Changed),
                QWK_CHROME_PROPERTIES(QWK_CONNECT, QWK_CONNECT)
#undef QWK_CONNECT
                    QObject::connect(chrome, &WindowChrome::stayOnTopToggled, owner,
                                     &QuickChromeAttached::stayOnTopToggled),
                QObject::connect(chrome, &WindowChrome::buttonActivated, owner,
                                 &QuickChromeAttached::buttonActivated),
                QObject::connect(chrome, &QObject::destroyed, owner, [this] { chromeDestroyed(); }),
            };

            m_owner->pending.apply(chrome, owner, current);
            if (!current())
                return;
            if (m_owner->item && m_owner->role != WindowChrome::NoRole)
                QuickChromePrivate::get(chrome)->roles().registerItem(owner);
        }
        if (current())
            m_owner->emitWindowPropertiesChanged();
    }

    void QuickChromeAttachedPrivate::emitWindowPropertiesChanged() {
        Q_Q(QuickChromeAttached);
        const QPointer<QuickChromeAttached> self(q);
#define QWK_SIGNAL(TYPE, NAME, ...) &QuickChromeAttached::NAME##Changed,
        for (const auto signal : {QWK_CHROME_PROPERTIES(QWK_SIGNAL, QWK_SIGNAL)}) {
#undef QWK_SIGNAL
            if (!self) [[unlikely]]
                return;
            Q_EMIT(q->*signal)();
        }
    }

    WindowChrome::Role QuickChromeAttached::role() const {
        Q_D(const QuickChromeAttached);
        return d->role;
    }

    void QuickChromeAttached::setRole(WindowChrome::Role role) {
        Q_D(QuickChromeAttached);
        if (d->role == role)
            return;
        d->role = role;
        const QPointer<QuickChromeAttached> self(this);
        if (const auto current = chrome(); current && d->item) {
            auto &roles = QuickChromePrivate::get(current)->roles();
            if (role == WindowChrome::NoRole)
                roles.unregisterItem(this);
            else
                roles.registerItem(this);
        } else {
            d->binding.ensureChrome();
        }
        if (self)
            Q_EMIT roleChanged();
    }

    void QuickChromeAttached::resetRole() {
        setRole(WindowChrome::NoRole);
    }

    template <class Write>
    void QuickChromeAttachedPrivate::writeProperty(ChromeSettings::Field field,
                                                   void (QuickChromeAttached::*signal)(),
                                                   void (ChromeSettings::*reset)(), Write write) {
        if (const auto current = binding.chrome()) {
            // A write during replay supersedes any pending value of the same property.
            if (pending.fields.testFlag(field)) {
                pending.fields.setFlag(field, false);
                (pending.values.*reset)();
            }
            write(*current);
            return;
        }
        Q_Q(QuickChromeAttached);
        const ChromeSettings previous = pending.values;
        write(pending.values);
        pending.fields |= field;
        const QPointer<QuickChromeAttached> self(q);
        if (previous.differences(pending.values))
            Q_EMIT(q->*signal)();
        if (self)
            binding.ensureChrome();
    }

    /*
     * The window properties read the window chrome if it exists, and the kept or default values
     * otherwise. A write without a window chrome is kept and creates the window chrome if a window
     * is known.
     */
#define QWK_FORWARD_PROPERTY(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                               \
    TYPE QuickChromeAttached::GET() const {                                                        \
        Q_D(const QuickChromeAttached);                                                            \
        const auto current = d->binding.chrome();                                                  \
        return current ? current->GET() : d->pending.values.GET();                                 \
    }                                                                                              \
    void QuickChromeAttached::set##SUFFIX(SettingArgument<TYPE> value) {                           \
        Q_D(QuickChromeAttached);                                                                  \
        d->writeProperty(ChromeSettings::SUFFIX##Field, &QuickChromeAttached::NAME##Changed,       \
                         &ChromeSettings::reset##SUFFIX,                                           \
                         [&value](auto &target) { target.set##SUFFIX(value); });                   \
    }                                                                                              \
    void QuickChromeAttached::reset##SUFFIX() {                                                    \
        Q_D(QuickChromeAttached);                                                                  \
        d->writeProperty(ChromeSettings::SUFFIX##Field, &QuickChromeAttached::NAME##Changed,       \
                         &ChromeSettings::reset##SUFFIX,                                           \
                         [](auto &target) { target.reset##SUFFIX(); });                            \
    }
    QWK_CHROME_SETTINGS(QWK_FORWARD_PROPERTY)
#undef QWK_FORWARD_PROPERTY

    bool QuickChromeAttached::isMaximizeButtonEnabled() const {
        const auto current = chrome();
        return current && current->isMaximizeButtonEnabled();
    }

    WindowChrome::Effect QuickChromeAttached::activeEffect() const {
        const auto current = chrome();
        return current ? current->activeEffect() : WindowChrome::NoEffect;
    }

    int QuickChromeAttached::titleBarHeight() const {
        return TitleBarButton::height;
    }

    int QuickChromeAttached::titleButtonWidth() const {
        return TitleBarButton::buttonWidth;
    }

    int QuickChromeAttached::nativeAreaWidth() const {
        return TitleBarButton::nativeAreaWidth;
    }

    QString QuickChromeAttached::buttonObjectName(WindowChrome::Role role) const {
        const auto button = TitleBarButton::find(role);
        return button ? QString::fromUtf8(button->objectName) : QString();
    }

    QString QuickChromeAttached::buttonAccessibleName(WindowChrome::Role role, bool checked) const {
        Q_D(const QuickChromeAttached);
        if (const auto engine = qmlEngine(d->target))
            engine->markCurrentFunctionAsTranslationBinding();
        const auto button = TitleBarButton::find(role);
        return button ? button->accessibleName(checked) : QString();
    }

    bool QuickChromeAttached::isButtonChecked(WindowChrome::Role role, bool maximized,
                                              bool fullScreen, bool stayOnTop) const {
        const auto button = TitleBarButton::find(role);
        return button && button->isChecked({maximized, fullScreen, stayOnTop});
    }

    bool QuickChromeAttached::isButtonEnabled(WindowChrome::Role role, bool chromeEnabled,
                                              bool maximizeEnabled) const {
        const auto button = TitleBarButton::find(role);
        return button && button->isEnabled(chromeEnabled, maximizeEnabled);
    }

    bool QuickChromeAttached::isButtonVisible(WindowChrome::Role role, int flags, bool stayOnTop,
                                              bool fullScreen) const {
        const auto button = TitleBarButton::find(role);
        return button &&
               button->isVisible({Qt::WindowFlags::fromInt(flags), stayOnTop, fullScreen});
    }

    bool QuickChromeAttached::hasButtonHint(int flags, int hint) const {
        return TitleBarButton::hasButtonHint(Qt::WindowFlags::fromInt(flags), Qt::WindowType(hint));
    }

    bool QuickChromeAttached::isEffectSupported(WindowChrome::Effect effect) const {
        return WindowChrome::isEffectSupported(effect);
    }

    bool QuickChromeAttached::isFeatureSupported(WindowChrome::Feature feature) const {
        if (const auto current = chrome(); current && current->isEnabled())
            return QuickChromePrivate::get(current)->supports(feature);
        return WindowChrome::isFeatureSupported(feature);
    }

    void QuickChromeAttached::showSystemMenu(QPoint globalPos) {
        if (const auto current = chrome())
            current->showSystemMenu(globalPos);
    }

    void QuickChromeAttached::queueButtonClick(WindowChrome::Role role) {
        if (const auto current = chrome())
            QuickChromePrivate::get(current)->attachment.queueButtonClick(role);
    }

    void QuickChromeAttached::activateButton(WindowChrome::Role role,
                                             WindowChrome::ButtonActivation activation) {
        if (const auto current = chrome())
            current->activateButton(role, activation);
    }

    void
        QuickChromeAttached::performDefaultButtonAction(WindowChrome::Role role,
                                                        WindowChrome::ButtonActivation activation) {
        if (const auto current = chrome())
            current->performDefaultButtonAction(role, activation);
    }

    void QuickChromeAttached::setButtonHandler(WindowChrome::Role role, const QJSValue &handler) {
        if (!handler.isCallable() && !handler.isNull() && !handler.isUndefined()) {
            qmlWarning(this) << "The button handler of"
                             << QMetaEnum::fromType<WindowChrome::Role>().valueToKey(role)
                             << "is not a function.";
            return;
        }
        Q_D(QuickChromeAttached);
        if (const auto current = d->binding.chrome()) {
            d->pending.handlers.remove(role);
            current->setButtonHandler(role, QuickButtonHandlerAdapter::adapt(handler, this));
            return;
        }
        if (handler.isCallable())
            d->pending.handlers.insert(role, handler);
        else
            d->pending.handlers.remove(role);
        d->binding.ensureChrome();
    }

    QList<int> QuickChromeAttached::titleButtonRoles() const {
        QList<int> roles;
        for (const auto &button : TitleBarButton::trailing())
            roles.append(int(button.role));
        return roles;
    }

    bool QuickChromeAttached::usesNativeButtons() const {
        return TitleBarButton::usesNativeButtons(chrome());
    }

    QuickChromeQmlType::~QuickChromeQmlType() = default;

    QuickChromeAttached *QuickChromeQmlType::qmlAttachedProperties(QObject *object) {
        return new QuickChromeAttached(object);
    }

}

#include "quickchromeattached.moc"
