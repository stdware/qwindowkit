/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "widgetchrome.h"
#include "widgetchrome_p.h"
#include "widgetdrawnborder_p.h"

#include <QtCore/QHash>
#include <QtCore/QMetaEnum>
#include <QtGui/QMouseEvent>
#include <QtWidgets/QApplication>

#include <QtWidgets/private/qwidget_p.h>

#include <QWKCore/private/platformbackend_p.h>

#include <limits>

QT_BEGIN_NAMESPACE
// Qt Widgets defines the variable with the export macro, which is empty for a static build of Qt.
extern Q_WIDGETS_EXPORT QWidget *qt_button_down;
QT_END_NAMESPACE

namespace QWK {

    /** @brief Name of the dynamic property that stores the role of a widget. */
    static constexpr char kRoleProperty[] = "qwkChromeRole";

    /**
     * @brief Observer of the events that can change the widget with the role NativeButtonArea or
     *        its geometry.
     *
     * Role changes on any descendant can introduce a new area. Geometry and visibility changes
     * affect only existing areas and their ancestors.
     */
    class WidgetAreaTracker final : public QObject {
        Q_OBJECT
    public:
        explicit WidgetAreaTracker(WidgetChromePrivate *owner) : m_owner(owner) {
            owner->widget()->installEventFilter(this);
        }
        ~WidgetAreaTracker() override;
        void refresh();

    protected:
        bool eventFilter(QObject *obj, QEvent *event) override {
            switch (event->type()) {
                case QEvent::Move:
                case QEvent::Resize:
                case QEvent::Show:
                case QEvent::Hide:
                    if (obj == m_owner->host() || m_observedWidgets.contains(obj)) {
                        const QPointer<QObject> receiver(obj);
                        m_owner->notifyRoleGeometryChanged();
                        return !receiver;
                    }
                    break;
                case QEvent::DynamicPropertyChange:
                    if (static_cast<QDynamicPropertyChangeEvent *>(event)->propertyName() !=
                        kRoleProperty)
                        break;
                    [[fallthrough]];
                case QEvent::ChildAdded:
                case QEvent::ChildRemoved:
                case QEvent::ParentChange:
                case QEvent::LayoutRequest:
                    scheduleUpdate();
                    break;
                default:
                    break;
            }
            return false;
        }

    private:
        /**
         * @brief Updates the tracking when control returns to the event loop, because the events
         *        arrive while Qt changes the widget tree.
         */
        void scheduleUpdate() {
            if (m_pending)
                return;
            m_pending = true;
            QMetaObject::invokeMethod(
                this,
                [this] {
                    m_pending = false;
                    refresh();
                },
                Qt::QueuedConnection);
        }

        WidgetChromePrivate *const m_owner;
        // A dynamic role can first appear on any descendant. Only candidates and their
        // ancestors require immediate geometry notifications.
        QHash<QWidget *, QPointer<QWidget>> m_descendants;
        QList<QPointer<QObject>> m_observedWidgets;
        bool m_pending = false;

        Q_DISABLE_COPY_MOVE(WidgetAreaTracker)
    };

    WidgetAreaTracker::~WidgetAreaTracker() = default;

    void WidgetAreaTracker::refresh() {
        if (m_owner->isHostBeingDestroyed())
            return;
        const auto host = m_owner->widget();
        QList<QPointer<QObject>> observed;
        QHash<QWidget *, QPointer<QWidget>> descendants;
        for (auto child : host->findChildren<QWidget *>()) {
            if (child->window() != host)
                continue;
            if (!m_descendants.take(child))
                child->installEventFilter(this);
            descendants.insert(child, child);
            if (WidgetChrome::role(child) != WindowChrome::NativeButtonArea)
                continue;
            for (auto item = child; item && item != host; item = item->parentWidget()) {
                if (observed.contains(item))
                    break;
                observed.append(item);
            }
        }
        for (const auto &former : std::as_const(m_descendants)) {
            if (former)
                former->removeEventFilter(this);
        }
        m_descendants = std::move(descendants);
        m_observedWidgets = std::move(observed);
        m_owner->notifyRoleGeometryChanged();
    }

    /** @brief Converts the value of the dynamic property to a role. */
    [[nodiscard]] static WindowChrome::Role roleFromProperty(const QVariant &value) {
        if (!value.isValid())
            return WindowChrome::NoRole;
        if (value.typeId() == QMetaType::QString || value.typeId() == QMetaType::QByteArray) {
            const auto metaEnum = QMetaEnum::fromType<WindowChrome::Role>();
            const auto key = value.typeId() == QMetaType::QString ? value.toString().toUtf8()
                                                                  : value.toByteArray();
            if (key.contains('\0'))
                return WindowChrome::NoRole;
            const auto role = metaEnum.keyToValue64(key.constData());
            return role ? WindowChrome::Role(*role) : WindowChrome::NoRole;
        }
        switch (value.typeId()) {
            case QMetaType::Char:
            case QMetaType::SChar:
            case QMetaType::UChar:
            case QMetaType::Short:
            case QMetaType::UShort:
            case QMetaType::Int:
            case QMetaType::UInt:
            case QMetaType::Long:
            case QMetaType::ULong:
            case QMetaType::LongLong:
            case QMetaType::ULongLong:
                break;
            default:
                if (value.metaType() != QMetaType::fromType<WindowChrome::Role>())
                    return WindowChrome::NoRole;
        }
        bool ok = false;
        const auto role = value.toLongLong(&ok);
        if (!ok || role < WindowChrome::NoRole || role > WindowChrome::NativeButtonArea)
            return WindowChrome::NoRole;
        return WindowChrome::Role(role);
    }

    WidgetChromePrivate::WidgetChromePrivate() = default;

    WidgetChromePrivate::~WidgetChromePrivate() = default;

    QWidget *WidgetChromePrivate::widget() const {
        return static_cast<QWidget *>(host());
    }

    QWindow *WidgetChromePrivate::hostWindow() const {
        return widget()->windowHandle();
    }

    QSize WidgetChromePrivate::hostSize() const {
        return widget()->size();
    }

    Qt::WindowFlags WidgetChromePrivate::hostFlags() const {
        return widget()->windowFlags();
    }

    void WidgetChromePrivate::setHostFlags(Qt::WindowFlags flags) {
        /*
         * QWidget::setWindowFlags() hides a visible window and can recreate the native window.
         * The flags are therefore stored in the widget without telling the window system, which
         * create() reads, and applied to an existing QWindow in place.
         */
        const auto w = widget();
        w->overrideWindowFlags(flags);
        if (const auto window = w->windowHandle())
            window->setFlags(flags);
    }

    void WidgetChromePrivate::setHostWindowStates(Qt::WindowStates states) {
        widget()->setWindowState(states);
    }

    bool WidgetChromePrivate::isHostBeingDestroyed() const {
        return QWidgetPrivate::get(widget())->data.in_destructor ||
               WindowChromePrivate::isHostBeingDestroyed();
    }

    void WidgetChromePrivate::watchHost(QObject *watcher) {
        /*
         * Without this attribute, Qt creates invisible native container windows for a native child
         * widget, which break the event handling of the window chrome.
         */
        widget()->setAttribute(Qt::WA_DontCreateNativeAncestors);
        widget()->installEventFilter(watcher);
    }

    WindowChrome::Role WidgetChromePrivate::itemRoleAt(const QPoint &scenePos) const {
        const auto host = widget();
        if (!host->rect().contains(scenePos))
            return WindowChrome::NoRole;
        /*
         * QWidget::childAt() returns the deepest visible child at the point and applies the
         * geometry, the masks and Qt::WA_TransparentForMouseEvents, as the mouse input of Qt does.
         */
        QWidget *w = host->childAt(scenePos);
        if (!w)
            w = host;
        for (; w; w = w->parentWidget()) {
            const auto role = WidgetChrome::role(w);
            if (isHitTestRole(role) && w->isEnabled()) {
                return role;
            }
            if (w == host)
                break;
        }
        return WindowChrome::NoRole;
    }

    QRect WidgetChromePrivate::roleRect(WindowChrome::Role role) const {
        const auto host = widget();
        const auto matches = [role, host](const QWidget *w) {
            return WidgetChrome::role(w) == role && w->isVisible() && w->window() == host;
        };
        if (matches(host))
            return host->rect();
        const auto children = host->findChildren<QWidget *>();
        for (const auto child : children) {
            if (matches(child))
                return {child->mapTo(host, QPoint()), child->size()};
        }
        return {};
    }

    WindowChromePrivate::CursorState WidgetChromePrivate::hostCursor() const {
        const auto w = widget();
        return {w->cursor(), w->testAttribute(Qt::WA_SetCursor)};
    }

    void WidgetChromePrivate::applyHostCursor(const CursorState &state) {
        // QWidget delivers Destroy before releasing its cursor storage.
        if (isHostBeingDestroyed())
            return;
        const auto w = widget();
        if (state.explicitCursor) {
            w->setCursor(state.cursor);
        } else {
            // unsetCursor() only clears this attribute on non-window widgets.
            w->setAttribute(Qt::WA_SetCursor, false);
            w->unsetCursor();
        }
    }

    void WidgetChromePrivate::releaseMouseGrab() {
        /*
         * At a mouse press, QWidgetWindow implicitly grabs the widget under the mouse in
         * qt_button_down, and no other widget receives mouse events until the release. A release
         * that arrives as a non-client message never reaches Qt, therefore the grab is released
         * with a synthetic release outside every widget. The grab is process-wide. A leave in
         * another window previously canceled a press in the owner window.
         */
        if (!qt_button_down || qt_button_down->window() != widget())
            return;
        static constexpr const auto invalidPos =
            QPoint{std::numeric_limits<int>::lowest(), std::numeric_limits<int>::lowest()};
        const auto event =
            new QMouseEvent(QEvent::MouseButtonRelease, invalidPos, invalidPos, invalidPos,
                            Qt::LeftButton, QGuiApplication::mouseButtons() & ~Qt::LeftButton,
                            QGuiApplication::keyboardModifiers());
        QCoreApplication::postEvent(qt_button_down, event);
        qt_button_down = nullptr;
    }

    void WidgetChromePrivate::backendCreated() {
        if (supports(WindowChrome::NativeButtons)) {
            m_areaTracker = std::make_unique<WidgetAreaTracker>(this);
            updateRoleTracking();
        }
        m_platformComponent = createWidgetPlatformComponent(this);
    }

    std::unique_ptr<DrawnBorder> WidgetChromePrivate::createDrawnBorder() {
        return std::make_unique<WidgetDrawnBorder>(this);
    }

    void WidgetChromePrivate::backendAboutToBeDestroyed() {
        m_platformComponent.reset();
        m_areaTracker.reset();
    }
    void WidgetChromePrivate::updateRoleTracking() {
        if (m_areaTracker)
            m_areaTracker->refresh();
    }
    WindowChromePrivate::HostResolution WidgetChromePrivate::resolveHost(QWindow *window,
                                                                         bool create) {
        /*
         * The class QWidgetWindow is not exported, therefore the widget of the window is found
         * among the top-level widgets.
         */
        if (!window->inherits("QWidgetWindow"))
            return std::nullopt;
        const auto widgets = QApplication::topLevelWidgets();
        for (const auto widget : widgets) {
            if (widget->windowHandle() == window)
                return create ? WidgetChrome::of(widget) : WidgetChrome::find(widget);
        }
        return std::nullopt;
    }

    /** @brief Registers the resolver of the Widgets module when the library is loaded. */
    static void registerWidgetHostResolver() {
        WindowChromePrivate::registerHostResolver(WidgetChromePrivate::resolveHost);
    }
    Q_CONSTRUCTOR_FUNCTION(registerWidgetHostResolver)

#if !defined(Q_OS_MACOS) && !defined(Q_OS_WINDOWS)
    std::unique_ptr<QObject>
        createWidgetPlatformComponent([[maybe_unused]] WidgetChromePrivate *d) {
        return {};
    }
#endif

    WidgetChrome::WidgetChrome(WidgetChromePrivate &d, QWidget *window) : WindowChrome(d, window) {
    }

    WidgetChrome::~WidgetChrome() = default;

    bool WidgetChrome::event(QEvent *event) {
        return WindowChrome::event(event);
    }

    WidgetChrome *WidgetChrome::of(QWidget *widget) {
        if (!widget)
            return nullptr;
        const auto window = widget->window();
        if (const auto chrome = find(window))
            return chrome;
#if defined(_DEBUG) || !defined(NDEBUG)
        if (window->inherits("QDockWidget")) {
            qWarning() << "QWK::WidgetChrome: QDockWidget is not supported as a window.";
        }
#endif
        return WindowChromePrivate::initialize(
            new WidgetChrome(*new WidgetChromePrivate(), window));
    }

    WidgetChrome *WidgetChrome::find(const QWidget *widget) {
        return WindowChromePrivate::findChildChrome<WidgetChrome>(widget ? widget->window()
                                                                         : nullptr);
    }

    WindowChrome::Role WidgetChrome::role(const QWidget *widget) {
        return widget ? roleFromProperty(widget->property(kRoleProperty)) : NoRole;
    }

    void WidgetChrome::setRole(QWidget *widget, Role role) {
        if (!widget)
            return;
        const QPointer<QWidget> guard(widget);
        widget->setProperty(kRoleProperty, role == NoRole ? QVariant() : QVariant(int(role)));
        if (const auto chrome = find(guard))
            chrome->d_func()->updateRoleTracking();
    }

    void WidgetChrome::resetRole(QWidget *widget) {
        setRole(widget, NoRole);
    }

    QWidget *WidgetChrome::widget() const {
        Q_D(const WidgetChrome);
        return d->widget();
    }

}

#include "widgetchrome.moc"
