// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#include <memory>
#include <type_traits>

#include <QtCore/qscopeguard.h>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QWKCore/qwkconfig.h>
#include <QWKCore/private/windowagentbase_p.h>
#include "systembuttoncases.h"
#ifdef Q_OS_WIN
#  include <QtCore/qt_windows.h>
#endif
#ifdef TEST_WIDGETS
#  include <QtWidgets/QApplication>
#  include <QtWidgets/QDockWidget>
#  include <QtWidgets/QHBoxLayout>
#  include <QWKWidgets/widgetwindowagent.h>
#endif
#ifdef TEST_QUICK
#  include <QtGui/QGuiApplication>
#  include <QWKQuick/quickwindowagent.h>
#endif

namespace {
    using Button = QWK::WindowAgentBase;

    // Exercise real public agents, delegates and base context state without installing any
    // native hooks or asking the OS to draw a border. Platform operations are recorded.
    class UnitContext : public QWK::AbstractWindowContext {
    public:
        static inline UnitContext *last = nullptr;
        static inline QString nextKey;
        QStringList hooks;
        QList<QPoint> menus;
        const QString keyValue = nextKey;

        UnitContext() {
            last = this;
        }
        ~UnitContext() override {
            if (last == this)
                last = nullptr;
        }
        QString key() const override {
            return keyValue;
        }
        void centralizeWindow() override {
            hooks.append("centralize");
        }
        void raiseWindow() override {
            hooks.append("raise");
        }
        void showSystemMenu(const QPoint &pos) override {
            hooks.append("menu");
            menus.append(pos);
        }
#ifdef Q_OS_MACOS
        void updateSystemButtonArea() override {
            hooks.append("system-button-area");
        }
#endif

    protected:
        void winIdChanged(WId, WId) override {}
    };

    // A key of "cocoa" enables the macOS-only safe-area handling of the Widgets agent.
    class ContextKeyGuard {
    public:
        explicit ContextKeyGuard(const QString &key) { UnitContext::nextKey = key; }
        ~ContextKeyGuard() { UnitContext::nextKey.clear(); }
    };

    class FactoryGuard {
    public:
        FactoryGuard() : previous(QWK::WindowAgentBasePrivate::windowContextFactoryMethod) {
            QWK::WindowAgentBasePrivate::windowContextFactoryMethod = []() -> QWK::AbstractWindowContext * {
                return new UnitContext;
            };
        }
        ~FactoryGuard() { QWK::WindowAgentBasePrivate::windowContextFactoryMethod = previous; }
    private:
        QWK::WindowAgentBasePrivate::WindowContextFactoryMethod previous;
    };

#ifdef TEST_WIDGETS
    auto titleSignal(const QWK::WidgetWindowAgent &) { return &QWK::WidgetWindowAgent::titleBarChanged; }
#endif
#ifdef TEST_QUICK
    auto titleSignal(const QWK::QuickWindowAgent &) { return &QWK::QuickWindowAgent::titleBarWidgetChanged; }
#endif

    void agentRows() {
        QTest::addColumn<bool>("quick");
#ifdef TEST_WIDGETS
        QTest::newRow("widgets") << false;
#endif
#ifdef TEST_QUICK
        QTest::newRow("quick") << true;
#endif
    }

    template <typename Callback>
    void withAgent(bool quick, Callback callback) {
        Q_UNUSED(quick)
#ifdef TEST_WIDGETS
        if (!quick) {
            QWidget window;
            QWK::WidgetWindowAgent agent;
            callback(window, agent);
        }
#endif
#ifdef TEST_QUICK
        if (quick) {
            QQuickWindow window;
            QWK::QuickWindowAgent agent;
            callback(window, agent);
        }
#endif
    }
}

class WindowAgentsTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void initTestCase() {
        qRegisterMetaType<Button::SystemButton>("SystemButton");
        qRegisterMetaType<Button::SystemButton>("QWK::WindowAgentBase::SystemButton");
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("offscreen"));
    }

    void setupIsSingleUse_data() { agentRows(); }
    void setupIsSingleUse() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Window = std::decay_t<decltype(window)>;
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            Window other;
            Item title;
#if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
            // Debug builds intentionally assert on invalid input.
            QVERIFY(!agent.setup(nullptr));
#endif
            QVERIFY(agent.setup(&window));
            QVERIFY(!agent.titleBar());
            agent.setTitleBar(&title);
            QVERIFY(!agent.setup(&window));
            QVERIFY(!agent.setup(&other));
#if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
            QVERIFY(!agent.setup(nullptr));
#endif
            QCOMPARE(agent.titleBar(), &title);
            QVERIFY(!window.isVisible());
            QVERIFY(!other.isVisible());
        });
    }

    // Without a factory method, each platform creates its own context. The hosts never create
    // a native window, therefore no platform resource is allocated.
    void defaultContextFactory_data() { agentRows(); }
    void defaultContextFactory() {
        QFETCH(bool, quick);
#if QWINDOWKIT_CONFIG(FORCE_QT_WINDOW_CONTEXT)
        const QString expected = QStringLiteral("qt");
#elif defined(Q_OS_WINDOWS)
        const QString expected = QStringLiteral("win32");
#elif defined(Q_OS_MACOS)
        const QString expected = QStringLiteral("cocoa");
#else
        // The offscreen platform is neither Wayland nor X11.
        const QString expected = QStringLiteral("qt");
#endif
        const auto previous = QWK::WindowAgentBasePrivate::windowContextFactoryMethod;
        QWK::WindowAgentBasePrivate::windowContextFactoryMethod = nullptr;
        const auto restore = qScopeGuard(
            [&] { QWK::WindowAgentBasePrivate::windowContextFactoryMethod = previous; });
        Q_UNUSED(quick)
#ifdef TEST_WIDGETS
        if (!quick) {
            struct Probe : QWK::WidgetWindowAgent {
                QString key() const { return d_ptr->context->key(); }
            };
            QWidget window;
            Probe agent;
            QVERIFY(agent.setup(&window));
            QCOMPARE(agent.key(), expected);
            QVERIFY(!window.testAttribute(Qt::WA_WState_Created));
        }
#endif
#ifdef TEST_QUICK
        if (quick) {
            struct Probe : QWK::QuickWindowAgent {
                QString key() const { return d_ptr->context->key(); }
            };
            QQuickWindow window;
            Probe agent;
            QVERIFY(agent.setup(&window));
            QCOMPARE(agent.key(), expected);
            QVERIFY(!window.handle());
        }
#endif
    }

#ifdef TEST_WIDGETS
    // Debug builds report the unsupported host. Setup succeeds in every build.
    void dockWidgetHostIsReported() {
        QDockWidget dock;
        QWK::WidgetWindowAgent agent;
#  if defined(_DEBUG) || !defined(NDEBUG)
        QTest::ignoreMessage(QtWarningMsg,
                             "QWK::WidgetWindowAgent: QWindowKit does not support QDockWidget as "
                             "top window.");
#  endif
        QVERIFY(agent.setup(&dock));
    }
#endif

    void setupAfterHostDestruction_data() { agentRows(); }
    void setupAfterHostDestruction() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &replacement, auto &agent) {
            using Window = std::decay_t<decltype(replacement)>;
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            auto host = std::make_unique<Window>();
            Item title;
            QVERIFY(agent.setup(host.get()));
            agent.setTitleBar(&title);
            host.reset();
            // Setup stays single-use even when the original host is gone.
            QVERIFY(!agent.setup(&replacement));
            QCOMPARE(agent.titleBar(), &title);
            QVERIFY(!replacement.isVisible());
        });
    }

    void setupBindsHost_data() { agentRows(); }
    void setupBindsHost() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Window = std::decay_t<decltype(window)>;
            QVERIFY(agent.setup(&window));
            auto ctx = UnitContext::last;
            QVERIFY(ctx);
            QCOMPARE(ctx->host(), static_cast<QObject *>(&window));
            QVERIFY(ctx->delegate());
            if constexpr (std::is_base_of_v<QWindow, Window>) {
                QCOMPARE(ctx->window(), static_cast<QWindow *>(&window));
            } else {
                // A native child must not create native ancestors, which would break the agent.
                QVERIFY(window.testAttribute(Qt::WA_DontCreateNativeAncestors));
                QVERIFY(!ctx->window()); // The hidden widget has no window handle yet.
            }
        });
    }

    void publicOperationsReachContext_data() { agentRows(); }
    void publicOperationsReachContext() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            QVERIFY(agent.setup(&window));
            auto ctx = UnitContext::last;
            ctx->hooks.clear();

            QVERIFY(!agent.windowAttribute("alpha").isValid());
            QVERIFY(agent.setWindowAttribute("alpha", 3));
            QCOMPARE(agent.windowAttribute("alpha").toInt(), 3);
            QCOMPARE(ctx->windowAttribute("alpha").toInt(), 3);
            QVERIFY(agent.setWindowAttribute("alpha", {}));
            QVERIFY(!ctx->windowAttribute("alpha").isValid());

            agent.centralize();
            agent.raise();
            agent.showSystemMenu(QPoint(7, 9));
            QCOMPARE(ctx->hooks, QStringList({"centralize", "raise", "menu"}));
            QCOMPARE(ctx->menus, QList<QPoint>({QPoint(7, 9)}));
            QVERIFY(!window.isVisible());
        });
    }

    void titleSignalsAndReset_data() { agentRows(); }
    void titleSignalsAndReset() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            QVERIFY(agent.setup(&window));
            // Declared before the items: destroying the current title bar emits the signal.
            Item *lastSignalItem = nullptr;
            bool stateReadyAtSignal = true;
            Item first, second, button, excluded;
            QSignalSpy changed(&agent, titleSignal(agent));
            QVERIFY(changed.isValid());
            QObject::connect(&agent, titleSignal(agent), &agent, [&](Item *item) {
                lastSignalItem = item;
                stateReadyAtSignal = stateReadyAtSignal && agent.titleBar() == item;
            });
            agent.setTitleBar(&first);
            QCOMPARE(changed.count(), 1);
            QCOMPARE(lastSignalItem, &first);
            agent.setSystemButton(Button::Close, &button);
            agent.setHitTestVisible(&excluded);
            agent.setTitleBar(&first);
            QCOMPARE(changed.count(), 1);
            QCOMPARE(agent.systemButton(Button::Close), &button);
            QVERIFY(agent.isHitTestVisible(&excluded));
            agent.setTitleBar(&second);
            QCOMPARE(changed.count(), 2);
            QCOMPARE(lastSignalItem, &second);
            QVERIFY(stateReadyAtSignal);
            QCOMPARE(agent.titleBar(), &second);
            QVERIFY(!agent.systemButton(Button::Close));
            QVERIFY(!agent.isHitTestVisible(&excluded));
        });
    }

    void systemButtonSignals_data() { agentRows(); }
    void systemButtonSignals() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Agent = std::decay_t<decltype(agent)>;
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            QVERIFY(agent.setup(&window));
            Item first, second;
            QSignalSpy changed(&agent, &Agent::systemButtonChanged);
            QVERIFY(changed.isValid());
            Button::SystemButton lastRole = Button::Unknown;
            Item *lastItem = nullptr;
            bool stateReadyAtSignal = true;
            QObject::connect(&agent, &Agent::systemButtonChanged, &agent,
                             [&](Button::SystemButton role, Item *item) {
                lastRole = role;
                lastItem = item;
                stateReadyAtSignal = stateReadyAtSignal && agent.systemButton(role) == item;
            });
            for (auto role : {Button::WindowIcon, Button::Help, Button::Minimize,
                              Button::Maximize, Button::Close}) {
                const int before = changed.count();
                agent.setSystemButton(role, &first);
                QCOMPARE(lastRole, role);
                QCOMPARE(lastItem, &first);
                agent.setSystemButton(role, &first);
                QCOMPARE(changed.count(), before + 1);
                agent.setSystemButton(role, &second);
                QCOMPARE(agent.systemButton(role), &second);
                QCOMPARE(lastItem, &second);
                QCOMPARE(changed.count(), before + 2);
                agent.setSystemButton(role, nullptr);
                QVERIFY(!agent.systemButton(role));
                QVERIFY(!lastItem);
                QCOMPARE(changed.count(), before + 3);
                agent.setSystemButton(role, nullptr);
                QCOMPARE(changed.count(), before + 3);
            }
            QVERIFY(stateReadyAtSignal);
        });
    }

    void systemButtonBoundaries_data() {
        QTest::addColumn<bool>("quick");
        QTest::addColumn<int>("value");
        QTest::addColumn<bool>("valid");
        for (const auto &row : QwkTest::systemButtonCases) {
#ifdef TEST_WIDGETS
            QTest::newRow(qPrintable(QString("widgets-%1").arg(row.name)))
                << false << row.value << row.valid;
#endif
#ifdef TEST_QUICK
            QTest::newRow(qPrintable(QString("quick-%1").arg(row.name)))
                << true << row.value << row.valid;
#endif
        }
    }

    void systemButtonBoundaries() {
        QFETCH(bool, quick);
        QFETCH(int, value);
        QFETCH(bool, valid);
        withAgent(quick, [=](auto &window, auto &agent) {
            using Agent = std::decay_t<decltype(agent)>;
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            QVERIFY(agent.setup(&window));
            Item original, replacement;
            for (auto role : {Button::WindowIcon, Button::Help, Button::Minimize, Button::Maximize,
                              Button::Close})
                agent.setSystemButton(role, &original);
            QSignalSpy changed(&agent, &Agent::systemButtonChanged);
            QVERIFY(changed.isValid());
            const auto role = static_cast<Button::SystemButton>(value);
            QCOMPARE(agent.systemButton(role), valid ? &original : nullptr);
            agent.setSystemButton(role, &replacement);
            QCOMPARE(agent.systemButton(role), valid ? &replacement : nullptr);
            agent.setSystemButton(role, &replacement);
            QCOMPARE(changed.count(), valid ? 1 : 0);
            for (auto other : {Button::WindowIcon, Button::Help, Button::Minimize, Button::Maximize,
                               Button::Close})
                QCOMPARE(agent.systemButton(other), other == role ? &replacement : &original);
            agent.setSystemButton(role, nullptr);
            QVERIFY(!agent.systemButton(role));
            agent.setSystemButton(role, nullptr);
            QCOMPARE(changed.count(), valid ? 2 : 0);
            for (auto other : {Button::WindowIcon, Button::Help, Button::Minimize, Button::Maximize,
                               Button::Close})
                QCOMPARE(agent.systemButton(other), other == role ? nullptr : &original);
        });
    }

    void hitTestVisibilityToggles_data() { agentRows(); }
    void hitTestVisibilityToggles() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            QVERIFY(agent.setup(&window));
            Item first, second;
            QVERIFY(!agent.isHitTestVisible(&first));
            agent.setHitTestVisible(&first);
            agent.setHitTestVisible(&first);
            agent.setHitTestVisible(&second);
            QVERIFY(agent.isHitTestVisible(&first));
            agent.setHitTestVisible(&first, false);
            QVERIFY(!agent.isHitTestVisible(&first));
            QVERIFY(agent.isHitTestVisible(&second));
            agent.setHitTestVisible(&first, false);
            agent.setHitTestVisible(&first, true);
            QVERIFY(agent.isHitTestVisible(&first));
        });
    }

    void destroyedRegistrations_data() { agentRows(); }
    void destroyedRegistrations() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            QVERIFY(agent.setup(&window));
            auto title = std::make_unique<Item>();
            auto button = std::make_unique<Item>();
            auto excluded = std::make_unique<Item>();
            agent.setTitleBar(title.get());
            agent.setSystemButton(Button::Close, button.get());
            agent.setHitTestVisible(excluded.get());
            button.reset();
            QVERIFY(!agent.systemButton(Button::Close));
            excluded.reset();
            title.reset();
            QVERIFY(!agent.titleBar());
            Item replacement;
            agent.setTitleBar(&replacement);
            QCOMPARE(agent.titleBar(), &replacement);
            QVERIFY(!agent.isHitTestVisible(&replacement));
            agent.setHitTestVisible(&replacement);
            QVERIFY(agent.isHitTestVisible(&replacement));
            agent.setHitTestVisible(&replacement, false);
            QVERIFY(!agent.isHitTestVisible(&replacement));
        });
    }

#if defined(Q_OS_MACOS) && defined(TEST_WIDGETS)
    void widgetSystemButtonArea() {
        const QString changed = QStringLiteral("system-button-area");
        QWidget window;
        window.resize(400, 300);
        QWidget title(&window);
        title.setGeometry(0, 0, 400, 40);
        auto area = new QWidget(&title);
        area->setGeometry(10, 5, 60, 20);
        // Move and resize events of hidden widgets are deferred until the widget is shown.
        window.show();
        QWK::WidgetWindowAgent agent;
        QVERIFY(agent.setup(&window));
        auto ctx = UnitContext::last;
        agent.setTitleBar(&title);
        ctx->hooks.clear();

        agent.setSystemButtonArea(area);
        QCOMPARE(agent.systemButtonArea(), area);
        QVERIFY(!agent.systemButtonAreaCallback()); // Hidden while an area widget is set.
        QVERIFY(ctx->systemButtonAreaCallback());
        QCOMPARE(ctx->systemButtonAreaCallback()(QSize()), QRect(10, 5, 60, 20));
        QCOMPARE(ctx->hooks, QStringList({changed}));

        agent.setSystemButtonArea(area);
        QCOMPARE(ctx->hooks.size(), 1);
        area->move(20, 6);
        area->resize(70, 22);
        QCOMPARE(ctx->hooks, QStringList({changed, changed, changed}));
        QCOMPARE(ctx->systemButtonAreaCallback()(QSize()), QRect(20, 6, 70, 22));

        delete area;
        QVERIFY(!agent.systemButtonArea());
        QVERIFY(!ctx->systemButtonAreaCallback());
        // The destroyed area still has a registered handler; clearing the area removes it.
        ctx->hooks.clear();
        agent.setSystemButtonArea(nullptr);
        QCOMPARE(ctx->hooks, QStringList({changed}));
        agent.setSystemButtonArea(nullptr);
        QCOMPARE(ctx->hooks.size(), 1);

        auto replacement = new QWidget(&title);
        agent.setSystemButtonArea(replacement);
        agent.setSystemButtonAreaCallback([](const QSize &size) {
            return QRect(QPoint(1, 2), size);
        });
        QVERIFY(!agent.systemButtonArea());
        QVERIFY(agent.systemButtonAreaCallback());
        QCOMPARE(agent.systemButtonAreaCallback()(QSize(3, 4)), QRect(1, 2, 3, 4));
        replacement->move(30, 0);
        QCOMPARE(ctx->systemButtonAreaCallback()(QSize(3, 4)), QRect(1, 2, 3, 4));

        agent.setSystemButtonArea(replacement);
        QWidget otherTitle(&window);
        agent.setTitleBar(&otherTitle);
        QVERIFY(!agent.systemButtonArea());
        QVERIFY(!ctx->systemButtonAreaCallback());
    }

    void widgetSafeAreaFollowsTitleBar() {
        constexpr auto attribute = Qt::WA_ContentsMarginsRespectsSafeArea;
        ContextKeyGuard key(QStringLiteral("cocoa"));
        QWidget window;
        auto container = new QWidget(&window);
        auto title = new QWidget(container);
        auto button = new QWidget(title);
        auto sibling = new QWidget(&window);
        auto other = new QWidget(&window);
        for (auto widget : {&window, container, title, button, sibling, other})
            widget->setAttribute(attribute, true);

        auto agent = std::make_unique<QWK::WidgetWindowAgent>();
        QVERIFY(agent->setup(&window));
        QVERIFY(!window.testAttribute(attribute));
        QVERIFY(sibling->testAttribute(attribute));

        agent->setTitleBar(title);
        for (auto widget : {container, title, button})
            QVERIFY(!widget->testAttribute(attribute));
        QVERIFY(sibling->testAttribute(attribute));
        QVERIFY(other->testAttribute(attribute));

        // Children added later are handled by a queued update.
        auto late = new QWidget(title);
        late->setAttribute(attribute, true);
        QVERIFY(late->testAttribute(attribute));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
        QVERIFY(!late->testAttribute(attribute));

        agent->setTitleBar(other);
        for (auto widget : {container, title, button, late})
            QVERIFY(widget->testAttribute(attribute));
        QVERIFY(!other->testAttribute(attribute));

        agent.reset();
        QVERIFY(other->testAttribute(attribute));
    }

    void widgetSafeAreaTracksTitleBarSubtree() {
        constexpr auto attribute = Qt::WA_ContentsMarginsRespectsSafeArea;
        ContextKeyGuard key(QStringLiteral("cocoa"));
        QWidget window;
        auto windowLayout = new QHBoxLayout(&window);
        auto title = new QWidget;
        windowLayout->addWidget(title);
        auto titleLayout = new QHBoxLayout(title);
        auto child = new QWidget;
        titleLayout->addWidget(child);
        auto popup = new QWidget(title, Qt::Window); // A child window inside the title bar.
        std::ignore = new QObject(title);            // A child that is not a widget.
        for (auto widget : {&window, title, child, popup})
            widget->setAttribute(attribute, true);

        QWK::WidgetWindowAgent agent;
        QVERIFY(agent.setup(&window));
        agent.setTitleBar(title);
        QVERIFY(!title->testAttribute(attribute));
        QVERIFY(!child->testAttribute(attribute));
        QVERIFY(popup->testAttribute(attribute)); // A separate window keeps its safe area.

        // Unrelated events schedule no update.
        QEvent unrelated(QEvent::User);
        QCoreApplication::sendEvent(title, &unrelated);

        // A widget that leaves the title bar subtree gets its attribute back.
        child->setParent(&window);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
        QVERIFY(child->testAttribute(attribute));
        QVERIFY(!title->testAttribute(attribute));
        QVERIFY(popup->testAttribute(attribute));
    }

    void widgetSafeAreaOptOut_data() {
        QTest::addColumn<QString>("key");
        QTest::addColumn<bool>("disabled");
        QTest::newRow("environment") << QStringLiteral("cocoa") << true;
        QTest::newRow("non-cocoa-context") << QString() << false;
    }

    void widgetSafeAreaOptOut() {
        constexpr auto attribute = Qt::WA_ContentsMarginsRespectsSafeArea;
        QFETCH(QString, key);
        QFETCH(bool, disabled);
        ContextKeyGuard keyGuard(key);
        if (disabled)
            qputenv("QWK_DISABLE_SAFE_AREA_WORKAROUND", "1");
        QWidget window;
        auto title = new QWidget(&window);
        window.setAttribute(attribute, true);
        title->setAttribute(attribute, true);
        QWK::WidgetWindowAgent agent;
        QVERIFY(agent.setup(&window));
        agent.setTitleBar(title);
        qunsetenv("QWK_DISABLE_SAFE_AREA_WORKAROUND");
        QVERIFY(window.testAttribute(attribute));
        QVERIFY(title->testAttribute(attribute));
    }
#endif

#if defined(Q_OS_MACOS) && defined(TEST_QUICK)
    void quickSystemButtonArea() {
        const QString changed = QStringLiteral("system-button-area");
        QQuickWindow window;
        QQuickItem title(window.contentItem());
        title.setSize(QSizeF(400, 40));
        auto area = new QQuickItem(&title);
        area->setPosition(QPointF(10, 5));
        area->setSize(QSizeF(60, 20));
        QWK::QuickWindowAgent agent;
        QVERIFY(agent.setup(&window));
        auto ctx = UnitContext::last;
        agent.setTitleBar(&title);
        ctx->hooks.clear();

        agent.setSystemButtonArea(area);
        QCOMPARE(agent.systemButtonArea(), area);
        QVERIFY(!agent.systemButtonAreaCallback());
        QCOMPARE(ctx->systemButtonAreaCallback()(QSize()), QRect(10, 5, 60, 20));
        QCOMPARE(ctx->hooks, QStringList({changed}));

        // Geometry changes within one event loop iteration produce one deferred notification.
        area->setX(20);
        area->setY(6);
        area->setWidth(70);
        area->setHeight(22);
        QCOMPARE(ctx->hooks.size(), 1);
        QTRY_COMPARE(ctx->hooks.size(), 2);
        title.setX(3); // Parent movement changes the scene rectangle as well.
        QCOMPARE(ctx->systemButtonAreaCallback()(QSize()), QRect(23, 6, 70, 22));
        QTRY_COMPARE(ctx->hooks.size(), 3);

        // The callback of a destroyed area is removed in the next event loop iteration.
        delete area;
        QVERIFY(!agent.systemButtonArea());
        QTRY_VERIFY(!ctx->systemButtonAreaCallback());
        ctx->hooks.clear();
        agent.setSystemButtonArea(nullptr);
        QCOMPARE(ctx->hooks, QStringList({changed}));

        QQuickItem replacement(&title);
        agent.setSystemButtonArea(&replacement);
        agent.setSystemButtonAreaCallback([](const QSize &size) {
            return QRect(QPoint(1, 2), size);
        });
        QVERIFY(!agent.systemButtonArea());
        QCOMPARE(agent.systemButtonAreaCallback()(QSize(3, 4)), QRect(1, 2, 3, 4));

        agent.setSystemButtonArea(&replacement);
        QQuickItem otherTitle(window.contentItem());
        agent.setTitleBar(&otherTitle);
        QVERIFY(!agent.systemButtonArea());
        QVERIFY(!ctx->systemButtonAreaCallback());
    }

    void quickSystemButtonAreaFollowsTransform() {
        QQuickWindow window;
        QQuickItem title(window.contentItem());
        title.setSize(QSizeF(400, 40));
        QQuickItem area(&title);
        area.setPosition(QPointF(10, 5));
        area.setSize(QSizeF(60, 20));
        area.setTransformOrigin(QQuickItem::TopLeft);
        area.setScale(2);
        QWK::QuickWindowAgent agent;
        QVERIFY(agent.setup(&window));
        agent.setTitleBar(&title);
        agent.setSystemButtonArea(&area);
        // The native buttons are centered in the scene bounding rectangle of the area.
        QCOMPARE(UnitContext::last->systemButtonAreaCallback()(QSize()), QRect(10, 5, 120, 40));

        // Transform changes of the area notify the platform like geometry changes. Changes
        // within one event loop iteration produce one deferred notification.
        const QString changed = QStringLiteral("system-button-area");
        auto &hooks = UnitContext::last->hooks;
        hooks.clear();
        area.setRotation(90); // Rotation about the top-left corner.
        QCOMPARE(UnitContext::last->systemButtonAreaCallback()(QSize()), QRect(-30, 5, 40, 120));
        QTRY_COMPARE(hooks, QStringList({changed}));
        area.setScale(1);
        area.setTransformOrigin(QQuickItem::Center);
        QTRY_COMPARE(hooks, QStringList({changed, changed}));
        QCoreApplication::processEvents();
        QCOMPARE(hooks, QStringList({changed, changed}));
    }
#endif

    void survivingRegistrationsAfterTitleDestruction_data() {
        agentRows();
    }
    void survivingRegistrationsAfterTitleDestruction() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Agent = std::remove_reference_t<decltype(agent)>;
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            QVERIFY(agent.setup(&window));
            auto title = std::make_unique<Item>();
            Item button, excluded, replacement, third;
            QSignalSpy changed(&agent, titleSignal(agent));
            QSignalSpy buttons(&agent, &Agent::systemButtonChanged);
            agent.setTitleBar(title.get());
            agent.setSystemButton(Button::Close, &button);
            agent.setHitTestVisible(&excluded);
            buttons.clear();

            // Destroying the title bar has the effect of removing it. The registered objects
            // survive.
            title.reset();
            QVERIFY(!agent.titleBar());
            QCOMPARE(changed.count(), 2);
            QVERIFY(!changed.last().first().template value<Item *>());
            QCOMPARE(buttons.count(), 1);
            QCOMPARE(buttons.first().first().template value<Button::SystemButton>(), Button::Close);
            QVERIFY(!buttons.first().last().template value<Item *>());
            QVERIFY(!agent.systemButton(Button::Close));
            QVERIFY(!agent.isHitTestVisible(&excluded));

            agent.setTitleBar(&replacement);
            QCOMPARE(changed.count(), 3);
            agent.setSystemButton(Button::Close, &button);
            agent.setHitTestVisible(&excluded);
            buttons.clear();
            agent.setTitleBar(&replacement);
            QCOMPARE(changed.count(), 3);
            QCOMPARE(agent.systemButton(Button::Close), &button);
            QVERIFY(agent.isHitTestVisible(&excluded));

            // Replacing the title bar reports each unset system button.
            agent.setTitleBar(&third);
            QCOMPARE(changed.count(), 4);
            QCOMPARE(buttons.count(), 1);
            QVERIFY(!agent.systemButton(Button::Close));
            QVERIFY(!agent.isHitTestVisible(&excluded));
        });
    }

    // A title bar that has already been replaced reports nothing when it is destroyed.
    void replacedTitleDestructionIsSilent_data() {
        agentRows();
    }
    void replacedTitleDestructionIsSilent() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Agent = std::remove_reference_t<decltype(agent)>;
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            QVERIFY(agent.setup(&window));
            auto old = std::make_unique<Item>();
            Item current, button;
            agent.setTitleBar(old.get());
            agent.setTitleBar(&current);
            agent.setSystemButton(Button::Close, &button);
            QSignalSpy changed(&agent, titleSignal(agent));
            QSignalSpy buttons(&agent, &Agent::systemButtonChanged);
            old.reset();
            QCOMPARE(changed.count(), 0);
            QCOMPARE(buttons.count(), 0);
            QCOMPARE(agent.titleBar(), &current);
            QCOMPARE(agent.systemButton(Button::Close), &button);
        });
    }

    void firstTitleClearsEarlierRegistrations_data() {
        agentRows();
    }
    void firstTitleClearsEarlierRegistrations() {
        QFETCH(bool, quick);
        withAgent(quick, [](auto &window, auto &agent) {
            using Item = std::remove_pointer_t<decltype(agent.titleBar())>;
            QVERIFY(agent.setup(&window));
            Item title, button, excluded;
            agent.setSystemButton(Button::Close, &button);
            agent.setHitTestVisible(&excluded);
            agent.setTitleBar(&title);
            QVERIFY(!agent.systemButton(Button::Close));
            QVERIFY(!agent.isHitTestVisible(&excluded));
        });
    }
};

int main(int argc, char **argv) {
#ifdef Q_OS_WIN
    ::SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
#ifdef TEST_WIDGETS
    QApplication app(argc, argv);
#else
    QGuiApplication app(argc, argv);
#endif
    FactoryGuard guard;
    WindowAgentsTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_windowagents.moc"
