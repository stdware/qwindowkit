/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "titlebar.h"
#include "titlebar_p.h"

#include <QtCore/QEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QPainter>
#include <QtGui/QWindow>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QStyle>
#include <QtWidgets/QStyleOptionToolButton>
#include <QtWidgets/QToolButton>

#include <QWKCore/private/titlebarbutton_p.h>

#include <algorithm>

#include "widgetchrome.h"

using namespace Qt::StringLiterals;

namespace QWK {

    /** @brief Returns a two-state icon from the standard pixmaps of the style. */
    [[nodiscard]] static QIcon commandIcon(const QStyle *style, QStyle::StandardPixmap off,
                                           QStyle::StandardPixmap on) {
        const QIcon offIcon = style->standardIcon(off);
        const QIcon onIcon = style->standardIcon(on);
        QIcon icon;
        for (const int extent : {16, 24, 32, 48}) {
            const QSize size(extent, extent);
            icon.addPixmap(offIcon.pixmap(size), QIcon::Normal, QIcon::Off);
            icon.addPixmap(onIcon.pixmap(size), QIcon::Normal, QIcon::On);
        }
        return icon;
    }

    /**
     * @brief Draws the glyph of the stay-on-top or the full screen button into a square of a
     *        size.
     *
     * The stay-on-top glyph is a pin, whose head is filled in the checked state. The full screen
     * glyph consists of four corners, which point outwards in the unchecked state and inwards in
     * the checked state.
     */
    static void drawGlyph(QPainter *painter, WindowChrome::Role role, int extent, bool checked,
                          const QColor &color) {
        const qreal unit = extent / 16.0;
        QPen pen(color, std::max<qreal>(1, unit));
        pen.setCapStyle(Qt::FlatCap);
        pen.setJoinStyle(Qt::MiterJoin);
        painter->setPen(pen);
        painter->setRenderHint(QPainter::Antialiasing);
        const auto point = [unit](qreal x, qreal y) { return QPointF(x * unit, y * unit); };

        if (role == WindowChrome::StayOnTop) {
            const QRectF head(point(5.5, 2.5), point(10.5, 8.5));
            painter->setBrush(checked ? QBrush(color) : QBrush(Qt::NoBrush));
            painter->drawRect(head);
            painter->drawLine(point(3.5, 8.5), point(12.5, 8.5));
            painter->drawLine(point(8, 8.5), point(8, 14));
            return;
        }

        // Each corner is a polyline from the end of one arm over the vertex to the end of the
        // other.
        const qreal near = 2.5, far = 13.5, arm = 4;
        QList<QList<QPointF>> corners;
        if (!checked) {
            corners = {
                {point(near,       near + arm), point(near, near), point(near + arm, near)      },
                {point(far - arm,  near),       point(far,  near), point(far,        near + arm)},
                {point(far,        far - arm),  point(far,  far),  point(far - arm,  far)       },
                {point(near + arm, far),        point(near, far),  point(near,       far - arm) },
            };
        } else {
            const qreal inner = near + arm, outer = far - arm;
            corners = {
                {point(near,  inner), point(inner, inner), point(inner, near) },
                {point(outer, near),  point(outer, inner), point(far,   inner)},
                {point(far,   outer), point(outer, outer), point(outer, far)  },
                {point(inner, far),   point(inner, outer), point(near,  outer)},
            };
        }
        painter->setBrush(Qt::NoBrush);
        for (const auto &corner : std::as_const(corners))
            painter->drawPolyline(corner.constData(), int(corner.size()));
    }

    /** @brief Returns the drawn icon of the stay-on-top or the full screen button. */
    [[nodiscard]] static QIcon glyphIcon(const QWidget *widget, WindowChrome::Role role) {
        const QColor color = widget->palette().color(QPalette::WindowText);
        QIcon icon;
        for (const int extent : {16, 24, 32, 48}) {
            for (const bool checked : {false, true}) {
                QPixmap pixmap(extent, extent);
                pixmap.fill(Qt::transparent);
                QPainter painter(&pixmap);
                drawGlyph(&painter, role, extent, checked, color);
                painter.end();
                icon.addPixmap(pixmap, QIcon::Normal, checked ? QIcon::On : QIcon::Off);
            }
        }
        return icon;
    }

    /**
     * @brief Returns the title that the system shows for a window.
     *
     * QWidget writes the title with the placeholder "[*]" processed to its QWindow, which the
     * function returns if it exists. Without a QWindow, the function processes the documented
     * placeholder itself: a pair of placeholders is a literal "[*]", and a remaining placeholder
     * shows "*" if the window is modified and the style shows the modification in the title.
     */
    [[nodiscard]] static QString displayedTitle(const QWidget *window) {
        if (const QWindow *handle = window->windowHandle())
            return handle->title();
        const QString title = window->windowTitle();
        const bool modified =
            window->isWindowModified() &&
            window->style()->styleHint(QStyle::SH_TitleBar_ModifyNotification, nullptr, window);
        constexpr QStringView placeholder = u"[*]";
        QString result;
        result.reserve(title.size());
        qsizetype index = 0;
        while (index < title.size()) {
            qsizetype count = 0;
            while (QStringView(title).sliced(index).startsWith(placeholder)) {
                ++count;
                index += placeholder.size();
            }
            if (count == 0) {
                result.append(title.at(index++));
                continue;
            }
            for (qsizetype i = 0; i < count / 2; ++i)
                result.append(placeholder);
            if (count % 2 && modified)
                result.append(u'*');
        }
        return result;
    }

    /**
     * @brief Distinguishes a click from mouse release delivery from keyboard and API clicks.
     *
     * A queued release marker previously suppressed the next click if the release itself
     * produced no click. The marker is valid only during QToolButton::mouseReleaseEvent().
     */
    class SystemButton final : public QToolButton {
        Q_OBJECT
    public:
        using QToolButton::QToolButton;
        ~SystemButton() override;

        bool takeMouseClick() {
            return std::exchange(m_releasing, false);
        }

        void setActiveGlyph(bool active) {
            if (std::exchange(m_activeGlyph, active) != active)
                update();
        }

    protected:
        /*
         * The window flags determine the pin state. The default toggle followed by a
         * correction emitted two state changes even if a handler declined the action.
         */
        void nextCheckState() override {
            if (WidgetChrome::role(this) != WindowChrome::StayOnTop)
                QToolButton::nextCheckState();
        }

        /*
         * Maximize and full screen change their action and accessible name. Making them
         * checkable solely for QIcon::On exposed both commands as check boxes to UI Automation.
         */
        void initStyleOption(QStyleOptionToolButton *option) const override {
            QToolButton::initStyleOption(option);
            if (m_activeGlyph) {
                option->state &= ~QStyle::State_Off;
                option->state |= QStyle::State_On;
            }
        }

        void keyPressEvent(QKeyEvent *event) override {
            if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) &&
                !(event->modifiers() & ~Qt::KeypadModifier)) {
                event->accept();
                if (!event->isAutoRepeat())
                    click();
                return;
            }
            QToolButton::keyPressEvent(event);
        }

        void mouseReleaseEvent(QMouseEvent *event) override {
            const QPointer<SystemButton> self(this);
            const bool previous = std::exchange(m_releasing, true);
            QToolButton::mouseReleaseEvent(event);
            if (self)
                m_releasing = previous;
        }

    private:
        bool m_activeGlyph = false;
        bool m_releasing = false;
        Q_DISABLE_COPY_MOVE(SystemButton)
    };

    SystemButton::~SystemButton() = default;

    /** @brief Creates a flat system button with an object name and a role. */
    static SystemButton *createButton(QWidget *parent, const QString &objectName,
                                      WindowChrome::Role role) {
        const auto button = new SystemButton(parent);
        button->setObjectName(objectName);
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::TabFocus);
        button->setMinimumWidth(TitleBarButton::buttonWidth);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        WidgetChrome::setRole(button, role);
        return button;
    }

    /** @brief Event and signal subscriptions of a title bar to its current window. */
    class TitleBarWindowBinding final : public QObject {
        Q_OBJECT
    public:
        explicit TitleBarWindowBinding(TitleBarPrivate *owner) : m_owner(owner) {
        }
        ~TitleBarWindowBinding() override;
        void refresh(TitleBar *q);
        QPointer<QWidget> window;
        QPointer<WindowChrome> chrome;

    private:
        bool eventFilter(QObject *watched, QEvent *event) override;
        TitleBarPrivate *const m_owner;
        Q_DISABLE_COPY_MOVE(TitleBarWindowBinding)
    };
    TitleBarWindowBinding::~TitleBarWindowBinding() = default;
    void TitleBarWindowBinding::refresh(TitleBar *q) {
        QWidget *current = q->window();
        if (current == q)
            current = nullptr;
        if (current != window) {
            if (window)
                window->removeEventFilter(this);
            window = current;
            if (window)
                window->installEventFilter(this);
        }

        WindowChrome *currentChrome = window ? WidgetChrome::find(window) : nullptr;
        if (currentChrome != chrome) {
            if (chrome)
                QObject::disconnect(chrome, nullptr, this, nullptr);
            chrome = currentChrome;
            if (chrome) {
                for (auto signal :
                     {&WindowChrome::enabledChanged, &WindowChrome::maximizeButtonEnabledChanged,
                      &WindowChrome::nativeButtonsVisibleChanged})
                    QObject::connect(chrome, signal, this, [this] { m_owner->updateButtons(); });
                /*
                 * The stay-on-top action changes the flags without an event of the widget, and
                 * QWindow::flagsChanged exists only since Qt 6.10.
                 */
                QObject::connect(chrome, &WindowChrome::stayOnTopToggled, this,
                                 [this] { m_owner->updateButtonStates(); });
            }
        }
        m_owner->updateTitle();
        m_owner->updateButtons();
        m_owner->updateButtonStates();
    }
    bool TitleBarWindowBinding::eventFilter(QObject *watched, QEvent *event) {
        if (watched == window) {
            switch (event->type()) {
                case QEvent::WindowTitleChange:
                case QEvent::WindowIconChange:
                case QEvent::ModifiedChange:
                    m_owner->updateTitle();
                    break;
                case QEvent::WindowStateChange:
                    m_owner->updateButtonStates();
                    break;
                case QEvent::ChildAdded:
                case QEvent::ChildRemoved:
                    /*
                     * The window chrome is a child of the window. Its type is complete only after
                     * its constructor returns, therefore the lookup runs from the event loop.
                     */
                    QMetaObject::invokeMethod(
                        this, [this] { m_owner->watchWindow(); }, Qt::QueuedConnection);
                    break;
                case QEvent::Show:
                    m_owner->watchWindow();
                    break;
                default:
                    break;
            }
        }
        return QObject::eventFilter(watched, event);
    }

    TitleBarPrivate::TitleBarPrivate() : binding(std::make_unique<TitleBarWindowBinding>(this)) {
    }

    TitleBarPrivate::~TitleBarPrivate() = default;

    void TitleBarPrivate::init() {
        Q_Q(TitleBar);
        q->setMinimumHeight(TitleBarButton::height);
        q->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        WidgetChrome::setRole(q, WindowChrome::Caption);

        layout = new QHBoxLayout(q);
        layout->setContentsMargins({});
        layout->setSpacing(0);

        nativeArea = new QWidget(q);
        nativeArea->setObjectName(u"qwk-native-button-area"_s);
        nativeArea->setFixedWidth(TitleBarButton::nativeAreaWidth);
        WidgetChrome::setRole(nativeArea, WindowChrome::NativeButtonArea);

        for (const auto &spec : TitleBarButton::all()) {
            const auto button = createButton(q, QString::fromUtf8(spec.objectName), spec.role);
            buttons.insert(spec.role, button);
            QObject::connect(button, &QToolButton::clicked, q,
                             [this, button] { buttonClicked(button); });
        }
        const auto iconButton = buttons.value(WindowChrome::WindowIcon);
        iconButton->setMinimumWidth(TitleBarButton::height);
        iconButton->setIconSize({16, 16});

        titleLabel = new QLabel(q);
        titleLabel->setTextFormat(Qt::PlainText);
        titleLabel->setObjectName(u"qwk-title-label"_s);
        titleLabel->setAlignment(Qt::AlignCenter);

        const auto stayOnTopButton = buttons.value(WindowChrome::StayOnTop);
        const auto fullScreenButton = buttons.value(WindowChrome::FullScreen);
        const auto maximizeButton = buttons.value(WindowChrome::Maximize);
        stayOnTopButton->setCheckable(true);

        /*
         * The icons are set once, so that the application can replace them through button(). A
         * style sheet sends a style change to every child, which would otherwise reset them.
         */
        buttons.value(WindowChrome::Help)
            ->setIcon(q->style()->standardIcon(QStyle::SP_TitleBarContextHelpButton));
        stayOnTopButton->setIcon(glyphIcon(q, WindowChrome::StayOnTop));
        fullScreenButton->setIcon(glyphIcon(q, WindowChrome::FullScreen));
        buttons.value(WindowChrome::Minimize)
            ->setIcon(q->style()->standardIcon(QStyle::SP_TitleBarMinButton));
        maximizeButton->setIcon(
            commandIcon(q->style(), QStyle::SP_TitleBarMaxButton, QStyle::SP_TitleBarNormalButton));
        buttons.value(WindowChrome::Close)
            ->setIcon(q->style()->standardIcon(QStyle::SP_TitleBarCloseButton));

        layout->addWidget(nativeArea);
        layout->addWidget(iconButton);
        layout->addWidget(titleLabel, 1);
        for (const auto &spec : TitleBarButton::trailing())
            layout->addWidget(buttons.value(spec.role));

        watchWindow();
    }

    void TitleBarPrivate::watchWindow() {
        binding->refresh(q_ptr);
    }
    void TitleBarPrivate::updateTitle() {
        titleLabel->setText(binding->window ? displayedTitle(binding->window) : QString());
        const auto button = buttons.value(WindowChrome::WindowIcon);
        // A title change must not overwrite an icon supplied through button().
        if (button->icon().cacheKey() != windowIconKey)
            return;
        const QIcon icon = binding->window ? binding->window->windowIcon() : QIcon();
        windowIconKey = icon.cacheKey();
        button->setIcon(icon);
    }

    void TitleBarPrivate::updateButtons() {
        const bool native = TitleBarButton::usesNativeButtons(binding->chrome);
        const Qt::WindowFlags flags =
            binding->window ? binding->window->windowFlags() : Qt::WindowFlags();
        const bool enabled = binding->chrome && binding->chrome->isEnabled();
        const bool maximizeEnabled = binding->chrome && binding->chrome->isMaximizeButtonEnabled();
        nativeArea->setVisible(native);
        for (const auto &spec : TitleBarButton::all()) {
            const auto button = buttons.value(spec.role);
            button->setEnabled(spec.isEnabled(enabled, maximizeEnabled));
            button->setVisible(!native && spec.isVisible({flags, stayOnTopButtonVisible,
                                                          fullScreenButtonVisible}));
        }
    }

    void TitleBarPrivate::buttonClicked(SystemButton *button) {
        if (!button->takeMouseClick() && binding->chrome && binding->chrome->isEnabled())
            binding->chrome->activateButton(WidgetChrome::role(button));
    }

    void TitleBarPrivate::updateButtonStates() {
        const auto window = binding->window;
        const TitleBarButton::State state = {
            window && window->isMaximized(), window && window->isFullScreen(),
            window && window->windowFlags().testFlag(Qt::WindowStaysOnTopHint)};
        bool pinned = false;
        for (const auto &spec : TitleBarButton::all()) {
            const auto button = buttons.value(spec.role);
            const bool active = spec.isChecked(state);
            if (spec.role == WindowChrome::StayOnTop)
                pinned = active;
            else
                button->setActiveGlyph(active);
            button->setAccessibleName(spec.accessibleName(active));
        }
        // A toggled() handler can delete the title bar.
        buttons.value(WindowChrome::StayOnTop)->setChecked(pinned);
    }

    TitleBar::TitleBar(QWidget *parent) : TitleBar(*new TitleBarPrivate(), parent) {
    }

    TitleBar::TitleBar(TitleBarPrivate &d, QWidget *parent) : QWidget(parent), d_ptr(&d) {
        d.q_ptr = this;
        d.init();
    }

    TitleBar::~TitleBar() {
        Q_D(TitleBar);
        // QWidget destroys the menu widget after this destructor, which is no change to report.
        disconnect(d->menuWidgetDestroyed);
    }

    QWidget *TitleBar::menuWidget() const {
        Q_D(const TitleBar);
        return d->menuWidget;
    }

    void TitleBar::setMenuWidget(QWidget *widget) {
        Q_D(TitleBar);
        if (d->menuWidget == widget || widget == this || (widget && widget->isAncestorOf(this)))
            return;
        const QPointer<TitleBar> self(this);
        const auto revision = ++d->menuRevision;
        const auto current = [self, d, revision, widget] {
            return self && d->menuRevision == revision && d->menuWidget == widget;
        };
        disconnect(std::exchange(d->menuWidgetDestroyed, {}));
        // A destruction callback can install another menu. The most recent replacement wins.
        const QPointer<QWidget> previous = d->menuWidget;
        d->menuWidget = widget;
        if (widget) {
            d->menuWidgetDestroyed = connect(widget, &QObject::destroyed, this,
                                             [this] { Q_EMIT menuWidgetChanged(nullptr); });
            widget->setParent(this);
        }
        if (previous && (!self || previous != d->menuWidget))
            delete previous.data();
        if (!current()) [[unlikely]]
            return;
        if (widget) {
            WidgetChrome::setRole(widget, WindowChrome::Interactive);
            if (!current()) [[unlikely]]
                return;
            d->layout->insertWidget(d->layout->indexOf(d->titleLabel), widget);
            if (!current()) [[unlikely]]
                return;
            widget->show();
            if (!current()) [[unlikely]]
                return;
        }
        Q_EMIT menuWidgetChanged(widget);
    }

    void TitleBar::resetMenuWidget() {
        setMenuWidget(nullptr);
    }

    void TitleBarPrivate::setButtonVisible(bool &setting, bool visible,
                                           void (TitleBar::*changed)(bool)) {
        if (setting == visible)
            return;
        setting = visible;
        updateButtons();
        Q_EMIT(q_ptr->*changed)(visible);
    }

    bool TitleBar::isStayOnTopButtonVisible() const {
        Q_D(const TitleBar);
        return d->stayOnTopButtonVisible;
    }

    void TitleBar::setStayOnTopButtonVisible(bool visible) {
        Q_D(TitleBar);
        d->setButtonVisible(d->stayOnTopButtonVisible, visible,
                            &TitleBar::stayOnTopButtonVisibleChanged);
    }

    void TitleBar::resetStayOnTopButtonVisible() {
        setStayOnTopButtonVisible(false);
    }

    bool TitleBar::isFullScreenButtonVisible() const {
        Q_D(const TitleBar);
        return d->fullScreenButtonVisible;
    }

    void TitleBar::setFullScreenButtonVisible(bool visible) {
        Q_D(TitleBar);
        d->setButtonVisible(d->fullScreenButtonVisible, visible,
                            &TitleBar::fullScreenButtonVisibleChanged);
    }

    void TitleBar::resetFullScreenButtonVisible() {
        setFullScreenButtonVisible(false);
    }

    QAbstractButton *TitleBar::button(WindowChrome::Role role) const {
        Q_D(const TitleBar);
        return d->buttons.value(role);
    }

    QLabel *TitleBar::titleLabel() const {
        Q_D(const TitleBar);
        return d->titleLabel;
    }

    QWidget *TitleBar::nativeButtonArea() const {
        Q_D(const TitleBar);
        return d->nativeArea;
    }

    bool TitleBar::event(QEvent *event) {
        Q_D(TitleBar);
        switch (event->type()) {
            case QEvent::ParentChange:
            case QEvent::Show:
            case QEvent::LanguageChange:
            case QEvent::Polish:
                d->watchWindow();
                break;
            default:
                break;
        }
        return QWidget::event(event);
    }

}

#include "titlebar.moc"
