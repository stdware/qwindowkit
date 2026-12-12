/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <QWKCore/windowchrome.h>
#include <QWKCore/private/drawnborder_p.h>

#include <memory>

#include "../shared/offscreenwarnings.h"
#include "../shared/chromelifetime.h"
#include "../shared/chromeproperties.h"
#include "../shared/offscreenmain.h"

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using QWK::ChromeSettings;
using QWK::WindowChrome;
using QwkTest::FakeBackendGuard;

/*
 * Tests of the window chrome of a plain QWindow with the fake backend: the convergence of the
 * backend, the native handle and the window flags, the settings and their signals, the hit test
 * function, and the reentrancy of the native callbacks.
 */
class WindowChromeTest final : public QObject {
    Q_OBJECT
public:
    WindowChromeTest() = default;
    ~WindowChromeTest() override;

private Q_SLOTS:
    void initTestCase() {
        QwkTest::dropOffscreenPlatformWarnings();
        // Resolve by name before a typed connection or a QVariant conversion registers the type.
        const auto &meta = WindowChrome::staticMetaObject;
        for (int i = meta.enumeratorOffset(); i < meta.enumeratorCount(); ++i) {
            const auto entry = meta.enumerator(i);
            const auto name = QByteArray(meta.className()) + "::" + entry.name();
            QVERIFY2(QMetaType::fromName(name).isValid(), name.constData());
        }
    }

    void ofCreatesOneChromePerTopLevelWindow() {
        FakeBackendGuard guard;
        QWindow window;
        QVERIFY(!WindowChrome::find(&window));
        const auto chrome = WindowChrome::of(&window);
        QVERIFY(chrome);
        QCOMPARE(chrome->parent(), &window);
        QCOMPARE(WindowChrome::of(&window), chrome);
        QCOMPARE(WindowChrome::find(&window), chrome);
        QCOMPARE(chrome->window(), &window);

        QWindow child(&window);
        QVERIFY(!WindowChrome::of(&child));
        QVERIFY(!WindowChrome::of(nullptr));
        QVERIFY(!WindowChrome::find(nullptr));
    }

    void capabilitiesSurviveOverrideReset() {
        auto descriptor = QwkTest::fakeBackendDescriptor;
        QByteArray name = "临时后端"_ba;
        descriptor.name = name.data();
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = [&] {
            const QWK::BackendOverride selection(descriptor);
            return WindowChrome::of(&window);
        }();
        QVERIFY(chrome);
        const auto host = QWK::WindowChromePrivate::get(chrome);
        QCOMPARE(&QWK::BackendRegistry::select(), &QwkTest::fakeBackendDescriptor);
        descriptor = QWK::qtBackendDescriptor;
        name.fill('x');
        QCOMPARE(host->backend()->name(), u"临时后端"_s);
        QVERIFY(!descriptor.isFeatureSupported(WindowChrome::NativeButtons));
        QVERIFY(host->supports(WindowChrome::NativeButtons));
    }

    void destructionDuringCreation() {
        QwkTest::checkDestructionDuringCreation<WindowChrome, QWindow>();
    }

    void backendAttachesToTheNativeWindow() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        QVERIFY(chrome->isEnabled());
        QCOMPARE(guard.log.created, 1);
        QCOMPARE(guard.log.attached, 0);

        window.create();
        QCOMPARE(guard.log.attached, 1);
        QCOMPARE(guard.log.attachedIds.constLast(), window.winId());
        // The attachment applies the whole snapshot.
        QCOMPARE(guard.log.appliedFields.constLast(),
                 ChromeSettings::Fields(ChromeSettings::AllFields));

        window.destroy();
        QCOMPARE(guard.log.detached, 1);
        // The native window disappears, therefore its visible state is not restored.
        QCOMPARE(guard.log.restoreStates.constLast(), false);

        window.create();
        QCOMPARE(guard.log.attached, 2);
        QCOMPARE(guard.log.created, 1);
    }

    void chromeOfAnExistingNativeWindowAttachesAtOnce() {
        FakeBackendGuard guard;
        QWindow window;
        window.create();
        WindowChrome::of(&window);
        QCOMPARE(guard.log.attached, 1);
        QCOMPARE(guard.log.attachedIds.constLast(), window.winId());
    }

    void requiredFlagsAreAddedAndRemoved() {
        FakeBackendGuard guard;
        guard.config.nextRequiredFlags = Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint;
        QWindow window;
        window.setFlags(Qt::Window | Qt::WindowStaysOnTopHint);
        const auto chrome = WindowChrome::of(&window);
        QVERIFY(window.flags() & Qt::FramelessWindowHint);

        chrome->setEnabled(false);
        QCOMPARE(guard.log.destroyed, 1);
        // Only the flag that the chrome added is removed.
        QCOMPARE(window.flags(), Qt::Window | Qt::WindowStaysOnTopHint);

        chrome->resetEnabled();
        QCOMPARE(guard.log.created, 2);
        QVERIFY(window.flags() & Qt::FramelessWindowHint);

        delete chrome;
        QCOMPARE(window.flags(), Qt::Window | Qt::WindowStaysOnTopHint);
        QVERIFY(!WindowChrome::find(&window));
    }

    void flagsAreAddedAgainBeforeShow() {
        FakeBackendGuard guard;
        QWindow window;
        WindowChrome::of(&window);
        QVERIFY(window.flags() & Qt::FramelessWindowHint);

        // An assignment of the application after the chrome removes the flag.
        window.setFlags(Qt::Window);
        QVERIFY(QwkTest::showAndWait(&window));
        QVERIFY(window.flags() & Qt::FramelessWindowHint);
    }

    /**
     * @brief Checks that a visible QWindow host regains the required flags after the application
     *        changes its flags. Qt 6.10 and later report the change at once, and earlier versions
     *        converge at the next show.
     */
    void visibleWindowRegainsTheRequiredFlags() {
        FakeBackendGuard guard;
        QWindow window;
        WindowChrome::of(&window);
        QVERIFY(QwkTest::showAndWait(&window));
        window.setFlags(Qt::Window | Qt::WindowStaysOnTopHint);
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        QCOMPARE(window.flags(), Qt::Window | Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint);
#else
        QVERIFY(!(window.flags() & Qt::FramelessWindowHint));
        window.hide();
        window.show();
        QVERIFY(window.flags() & Qt::FramelessWindowHint);
#endif
    }

    void disablingDetachesAndRestores() {
        FakeBackendGuard guard;
        QWindow window;
        window.create();
        const auto chrome = WindowChrome::of(&window);
        QSignalSpy spy(chrome, &WindowChrome::enabledChanged);
        chrome->setEnabled(false);
        QCOMPARE(spy.size(), 1);
        QCOMPARE(guard.log.detached, 1);
        // The window remains, therefore the backend restores the visible native state.
        QCOMPARE(guard.log.restoreStates.constLast(), true);
        chrome->setEnabled(false);
        QCOMPARE(spy.size(), 1);

        chrome->resetEnabled();
        QCOMPARE(guard.log.attached, 2);
        QCOMPARE(spy.size(), 2);
    }

    void propertyContract_data() {
        QTest::addColumn<QByteArray>("name");
        const auto &meta = WindowChrome::staticMetaObject;
        for (int i = meta.propertyOffset(); i < meta.propertyCount(); ++i) {
            const auto property = meta.property(i);
            if (property.isWritable())
                QTest::newRow(property.name()) << QByteArray(property.name());
            else
                QVERIFY(!property.isResettable());
        }
    }

    void propertyContract() {
        QFETCH(QByteArray, name);
        const auto values = QwkTest::chromeProperties().value(name);
        QVERIFY(values.initial.isValid() && values.changed.isValid());
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        const auto &meta = WindowChrome::staticMetaObject;
        const auto property = meta.property(meta.indexOfProperty(name.constData()));
        QVERIFY(property.isResettable());
        QCOMPARE(property.read(chrome), values.initial);
        QCOMPARE(property.metaType(), values.changed.metaType());
        QSignalSpy changes(chrome, property.notifySignal());
        QVERIFY(changes.isValid());
        QVERIFY(property.write(chrome, values.initial));
        QVERIFY(changes.isEmpty());
        window.create();
        QVERIFY(property.write(chrome, values.changed));
        QCOMPARE(changes.size(), 1);
        QCOMPARE(changes.first(), QVariantList{values.changed});
        QVERIFY(property.write(chrome, values.changed));
        window.destroy();
        window.create();
        QCOMPARE(property.read(chrome), values.changed);
        QCOMPARE(changes.size(), 1);
        QVERIFY(property.reset(chrome));
        QCOMPARE(property.read(chrome), values.initial);
        QCOMPARE(changes.size(), 2);
        QCOMPARE(changes.last(), QVariantList{values.initial});
        QVERIFY(property.reset(chrome));
        QCOMPARE(changes.size(), 2);
    }

    void notificationCanResetItsOwnProperty() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        window.create();
        QSignalSpy changes(chrome, &WindowChrome::borderWidthChanged);
        connect(chrome, &WindowChrome::borderWidthChanged, chrome, [chrome](qreal width) {
            if (width == 3)
                chrome->resetBorderWidth();
        });
        chrome->setBorderWidth(3);
        QCOMPARE(changes.size(), 2);
        QCOMPARE(changes.first().first().toReal(), qreal(3));
        QCOMPARE(changes.last().first().toReal(), qreal(1));
        QCOMPARE(chrome->borderWidth(), qreal(1));
        QCOMPARE(guard.log.lastSettings.borderWidth(), qreal(1));
    }

    void maximizeAvailabilityNotifiesOnlyTransitions() {
        FakeBackendGuard guard;
        QWindow window;
        window.resize(400, 300);
        const auto chrome = WindowChrome::of(&window);
        window.create();
        QVERIFY(chrome->isMaximizeButtonEnabled());
        QSignalSpy changes(chrome, &WindowChrome::maximizeButtonEnabledChanged);
        window.setMinimumSize(window.size());
        window.setMaximumSize(window.size());
        QVERIFY(!chrome->isMaximizeButtonEnabled());
        chrome->setButtonHandler(WindowChrome::Maximize, [](auto) {});
        chrome->setButtonHandler(WindowChrome::Maximize, [](auto) {});
        chrome->setButtonHandler(WindowChrome::Maximize, {});
        window.setMinimumSize({1, 1});
        QVERIFY(chrome->isMaximizeButtonEnabled());
        QCOMPARE(changes.size(), 4);
        for (int i = 0; i < changes.size(); ++i)
            QCOMPARE(changes.at(i), QVariantList{bool(i % 2)});
    }

    void handlerReplacesItselfBeforeNestedActivation() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        QSignalSpy actions(chrome, &WindowChrome::buttonActivated);
        QStringList calls;
        chrome->setButtonHandler(WindowChrome::WindowIcon, [&](auto activation) {
            QCOMPARE(activation, WindowChrome::Click);
            calls << u"first"_s;
            chrome->setButtonHandler(WindowChrome::WindowIcon, [&](auto nested) {
                QCOMPARE(nested, WindowChrome::DoubleClick);
                calls << u"second"_s;
                chrome->setButtonHandler(WindowChrome::WindowIcon, {});
            });
            chrome->activateButton(WindowChrome::WindowIcon, WindowChrome::DoubleClick);
            calls << u"return"_s;
        });
        chrome->activateButton(WindowChrome::WindowIcon, WindowChrome::Click);
        QCOMPARE(calls, (QStringList{u"first"_s, u"second"_s, u"return"_s}));
        QVERIFY(!chrome->buttonHandler(WindowChrome::WindowIcon));
        QCOMPARE(actions.size(), 2);
        QCOMPARE(actions.first().at(1).value<WindowChrome::ButtonActivation>(),
                 WindowChrome::DoubleClick);
        QCOMPARE(actions.last().at(1).value<WindowChrome::ButtonActivation>(), WindowChrome::Click);
    }

    void recycledHandleInvalidatesOnlyItsOriginalAttachment() {
        FakeBackendGuard guard;
        QWindow first, second;
        const auto chrome = WindowChrome::of(&first);
        const auto other = WindowChrome::of(&second);
        first.create();
        second.create();
        const auto backend = QWK::WindowChromePrivate::get(chrome)->backend();
        const auto original = backend->attachmentGuard();
        const auto independent = QWK::WindowChromePrivate::get(other)->backend()->attachmentGuard();
        const auto id = backend->windowId();
        QVERIFY(original() && independent());
        backend->detach();
        QVERIFY(!original());
        backend->attach(id);
        QVERIFY(!original());
        const auto replacement = backend->attachmentGuard();
        QVERIFY(replacement() && independent());
        chrome->setEnabled(false);
        QVERIFY(!replacement());
        QVERIFY(independent());
        other->showSystemMenu({-10, 30});
        QCOMPARE(guard.log.menus, QList<QPoint>{QPoint(-10, 30)});
    }

    void settingsReachTheAttachedBackend() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);

        // Without a native window, the settings are only stored.
        chrome->setBorderColor(Qt::red);
        chrome->setWindowCornerPreference(WindowChrome::SquareCorners);
        QCOMPARE(guard.log.appliedFields.size(), 0);

        window.create();
        QCOMPARE(guard.log.appliedFields.size(), 1);
        QCOMPARE(guard.log.lastSettings.borderColor(), QColor(Qt::red));
        QCOMPARE(guard.log.lastSettings.windowCornerPreference(), WindowChrome::SquareCorners);

        QSignalSpy menuSpy(chrome, &WindowChrome::systemMenuEnabledChanged);
        chrome->setSystemMenuEnabled(false);
        QCOMPARE(guard.log.appliedFields.constLast(),
                 ChromeSettings::Fields(ChromeSettings::SystemMenuEnabledField));
        QCOMPARE(menuSpy.size(), 1);
        QCOMPARE(menuSpy.constFirst().constFirst().toBool(), false);

        // An unchanged value is neither applied nor signaled.
        chrome->setSystemMenuEnabled(false);
        QCOMPARE(guard.log.appliedFields.size(), 2);
        QCOMPARE(menuSpy.size(), 1);

        QSignalSpy corners(chrome, &WindowChrome::windowCornerPreferenceChanged);
        chrome->setWindowCornerPreference(WindowChrome::SmallRoundedCorners);
        chrome->setWindowCornerPreference(WindowChrome::SmallRoundedCorners);
        QCOMPARE(guard.log.appliedFields.size(), 3);
        QCOMPARE(guard.log.appliedFields.constLast(),
                 ChromeSettings::Fields(ChromeSettings::WindowCornerPreferenceField));
        QCOMPARE(corners.size(), 1);
        QCOMPARE(corners.constFirst().constFirst().value<WindowChrome::CornerPreference>(),
                 WindowChrome::SmallRoundedCorners);
        QCOMPARE(chrome->effectCornerRadius(), 0.0);
    }

    void effectIsRequestedAndReported() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        QSignalSpy requested(chrome, &WindowChrome::effectChanged);
        QSignalSpy active(chrome, &WindowChrome::activeEffectChanged);

        chrome->setEffect(WindowChrome::Mica);
        QCOMPARE(chrome->effect(), WindowChrome::Mica);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(requested.size(), 1);
        QCOMPARE(active.size(), 0);

        window.create();
        QCOMPARE(chrome->activeEffect(), WindowChrome::Mica);
        QCOMPARE(active.size(), 1);

        // The request is kept while the native window does not exist.
        window.destroy();
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(chrome->effect(), WindowChrome::Mica);
        window.create();
        QCOMPARE(chrome->activeEffect(), WindowChrome::Mica);

        guard.config.nextSupportsEffects = false;
        chrome->setEffect(WindowChrome::Acrylic);
        QCOMPARE(chrome->effect(), WindowChrome::Acrylic);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(active.size(), 4);
        for (int i = 0; i < active.size(); ++i)
            QCOMPARE(active.at(i).at(0).value<WindowChrome::Effect>(),
                     i % 2 == 0 ? WindowChrome::Mica : WindowChrome::NoEffect);
    }

    void normalizedSettingsAreUnchanged() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        QSignalSpy spy(chrome, &WindowChrome::effectTintChanged);
        chrome->setEffectTint(Qt::transparent);
        QCOMPARE(spy.size(), 0);
        chrome->setEffectTint(Qt::green);
        QCOMPARE(spy.size(), 1);
        QCOMPARE(chrome->effectTint(), QColor(Qt::green));
        chrome->setEffectCornerRadius(-1);
        QCOMPARE(chrome->effectCornerRadius(), 0.0);
    }

    void hitTestFunctionPrecedesTheItems() {
        FakeBackendGuard guard;
        QWindow window;
        window.resize(200, 100);
        const auto chrome = WindowChrome::of(&window);
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Interactive);

        chrome->setHitTestFunction([](QPoint pos) {
            if (pos.y() < 30)
                return pos.x() > 150 ? WindowChrome::Close : WindowChrome::Caption;
            if (pos.y() < 60)
                return WindowChrome::NativeButtonArea;
            return WindowChrome::NoRole;
        });
        QVERIFY(chrome->hitTestFunction());
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({160, 10}), WindowChrome::Close);
        // NativeButtonArea and NoRole defer to the items, of which a QWindow has none.
        QCOMPARE(chrome->roleAt({10, 40}), WindowChrome::Interactive);
        QCOMPARE(chrome->roleAt({10, 80}), WindowChrome::Interactive);
        // A point outside the window is not passed to the function.
        QCOMPARE(chrome->roleAt({-1, 10}), WindowChrome::Interactive);
        QCOMPARE(chrome->roleAt({10, 100}), WindowChrome::Interactive);

        chrome->setHitTestFunction({});
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Interactive);
    }

    void systemMenuRequiresTheNativeWindow() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        chrome->showSystemMenu({5, 6});
        QVERIFY(guard.log.menus.isEmpty());
        window.create();
        chrome->showSystemMenu({5, 6});
        QCOMPARE(guard.log.menus, QList<QPoint>{QPoint(5, 6)});
        guard.log.menus.clear();
        chrome->setSystemMenuEnabled(false);
        chrome->showSystemMenu({-20, 32});
        chrome->setEnabled(false);
        chrome->showSystemMenu({1, 2});
        chrome->resetEnabled();
        window.destroy();
        chrome->showSystemMenu({3, 4});
        window.create();
        chrome->showSystemMenu({5, 6});
        QCOMPARE(guard.log.menus, (QList<QPoint>{QPoint(-20, 32), QPoint(5, 6)}));
    }

    void explicitMenuRequiresSupport() {
        FakeBackendGuard guard;
        auto descriptor = QwkTest::fakeBackendDescriptor;
        descriptor.isFeatureSupported = [](WindowChrome::Feature feature) {
            return feature != WindowChrome::SystemMenu;
        };
        const QWK::BackendOverride selection(descriptor);
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        window.create();
        QVERIFY(guard.log.lastAttached);
        QVERIFY(!guard.log.lastAttached->supports(WindowChrome::SystemMenu));
        chrome->showSystemMenu({1, 2});
        QVERIFY(guard.log.menus.isEmpty());
    }

    void capabilitiesComeFromTheSelectedBackend() {
        {
            FakeBackendGuard guard;
            QVERIFY(WindowChrome::isEffectSupported(WindowChrome::Mica));
            QVERIFY(WindowChrome::isFeatureSupported(WindowChrome::NativeButtons));
        }
        // The offscreen platform has no native backend.
        QVERIFY(WindowChrome::isEffectSupported(WindowChrome::NoEffect));
        QVERIFY(!WindowChrome::isEffectSupported(WindowChrome::Mica));
        QVERIFY(!WindowChrome::isFeatureSupported(WindowChrome::SystemMenu));
        QCOMPARE(QWK::BackendRegistry::select().displayName(), u"qt"_s);
    }

    void callbackCanDeleteTheChromeDuringTheAttachment() {
        FakeBackendGuard guard;
        QWindow window;
        const QPointer<WindowChrome> chrome = WindowChrome::of(&window);
        guard.callbacks.onAttached = [&chrome](QWK::PlatformBackend *) { delete chrome.data(); };
        window.create();
        QVERIFY(!chrome);
        QCOMPARE(guard.log.destroyed, 1);
        QVERIFY(!WindowChrome::find(&window));
    }

    void callbackCanDeleteTheChromeDuringTheDetachment() {
        FakeBackendGuard guard;
        QWindow window;
        const QPointer<WindowChrome> chrome = WindowChrome::of(&window);
        window.create();
        guard.callbacks.onDetached = [&chrome](QWK::PlatformBackend *) { delete chrome.data(); };
        chrome->setEnabled(false);
        QVERIFY(!chrome);
        QVERIFY(!(window.flags() & Qt::FramelessWindowHint));
        QCOMPARE(guard.log.detached, 1);
        QCOMPARE(guard.log.destroyed, 1);
        QVERIFY(!WindowChrome::find(&window));
    }

    void callbackCanDeleteTheChromeDuringSurfaceDestruction() {
        FakeBackendGuard guard;
        QWindow window;
        const QPointer<WindowChrome> chrome = WindowChrome::of(&window);
        window.create();
        guard.callbacks.onDetached = [&](QWK::PlatformBackend *) {
            if (guard.log.detached > 1)
                return;
            delete chrome.data();
        };
        window.destroy();
        QVERIFY(!chrome);
        QCOMPARE(guard.log.detached, 1);
        QCOMPARE(guard.log.destroyed, 1);
    }

    void callbackCanDisableTheChromeDuringTheAttachment() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        guard.callbacks.onAttached = [chrome](QWK::PlatformBackend *) {
            chrome->setEnabled(false);
        };
        window.create();
        QVERIFY(!chrome->isEnabled());
        QCOMPARE(guard.log.destroyed, 1);
        QVERIFY(!(window.flags() & Qt::FramelessWindowHint));
    }

    void callbackCanChangeSettingsDuringTheApplication() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        window.create();
        bool reentered = false;
        guard.callbacks.onApply = [chrome, &reentered](QWK::PlatformBackend *) {
            if (std::exchange(reentered, true))
                return;
            chrome->setEffect(WindowChrome::Blur);
        };
        chrome->setEffect(WindowChrome::Mica);
        QCOMPARE(chrome->effect(), WindowChrome::Blur);
        QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
    }

    void destroyingTheWindowDestroysTheChrome() {
        FakeBackendGuard guard;
        auto window = std::make_unique<QWindow>();
        const QPointer<WindowChrome> chrome = WindowChrome::of(window.get());
        window->create();
        window.reset();
        QwkTest::checkHostDestruction(chrome.data(), guard.log);
    }

    void doubleClickRulesOfTheMaximizedState_data() {
        QTest::addColumn<int>("flags");
        QTest::addColumn<bool>("fullScreen");
        QTest::addColumn<bool>("expected");
        QTest::newRow("default decorations") << int(Qt::Window) << false << true;
        QTest::newRow("maximize hint")
            << int(Qt::Window | Qt::WindowMaximizeButtonHint) << false << true;
        QTest::newRow("other decoration hint")
            << int(Qt::Window | Qt::WindowTitleHint | Qt::WindowCloseButtonHint) << false << false;
        QTest::newRow("dialog without hints") << int(Qt::Dialog) << false << false;
        QTest::newRow("full screen") << int(Qt::Window) << true << false;
    }

    void doubleClickRulesOfTheMaximizedState() {
        QFETCH(int, flags);
        QFETCH(bool, fullScreen);
        QFETCH(bool, expected);

        FakeBackendGuard guard;
        // The rule ignores the required flags of the backend, which are no decoration hints.
        QWindow window;
        window.setFlags(Qt::WindowFlags(flags));
        WindowChrome::of(&window);
        window.resize(200, 100);
        if (fullScreen)
            window.showFullScreen();
        else
            window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const auto backend = guard.log.lastAttached;
        QVERIFY(backend);

        const auto states = window.windowStates();
        QCOMPARE(backend->host()->buttons.toggleMaximized(), expected);
        if (expected) {
            QTRY_VERIFY(window.windowStates() & Qt::WindowMaximized);
            QVERIFY(backend->host()->buttons.toggleMaximized());
            QTRY_VERIFY(!(window.windowStates() & Qt::WindowMaximized));
        } else {
            QCOMPARE(window.windowStates(), states);
        }
    }

    void drawnBorderFollowsTheStateOfTheWindow() {
        FakeBackendGuard guard;
        QWindow window;
        const auto chrome = WindowChrome::of(&window);
        QSignalSpy inactiveSpy(chrome, &WindowChrome::inactiveBorderColorChanged);
        QSignalSpy widthSpy(chrome, &WindowChrome::borderWidthChanged);
        window.resize(200, 100);
        QVERIFY(QwkTest::showAndWait(&window));
        const auto backend = guard.log.lastAttached;
        QVERIFY(backend);
        const auto d = backend->host();
        window.requestActivate();
        QTRY_VERIFY(window.isActive());
        // Without a color, no border is drawn.
        QVERIFY(!QWK::DrawnBorder::colorFor(*d).isValid());

        chrome->setBorderColor(Qt::blue);
        QCOMPARE(QWK::DrawnBorder::colorFor(*d), QColor(Qt::blue));
        chrome->setInactiveBorderColor(Qt::gray);
        QCOMPARE(inactiveSpy.size(), 1);
        QCOMPARE(chrome->inactiveBorderColor(), QColor(Qt::gray));
        QCOMPARE(QWK::DrawnBorder::colorFor(*d), QColor(Qt::blue));

        QWindow other;
        other.show();
        other.requestActivate();
        QTRY_VERIFY(!window.isActive());
        QCOMPARE(QWK::DrawnBorder::colorFor(*d), QColor(Qt::gray));
        window.requestActivate();
        QTRY_VERIFY(window.isActive());

        chrome->setBorderWidth(0);
        QCOMPARE(widthSpy.size(), 1);
        QCOMPARE(chrome->borderWidth(), 0.0);
        QVERIFY(!QWK::DrawnBorder::colorFor(*d).isValid());
        chrome->setBorderWidth(2);

        window.showMaximized();
        QTRY_VERIFY(window.windowStates() & Qt::WindowMaximized);
        QVERIFY(!QWK::DrawnBorder::colorFor(*d).isValid());
        window.showFullScreen();
        QTRY_VERIFY(window.windowStates() & Qt::WindowFullScreen);
        QVERIFY(!QWK::DrawnBorder::colorFor(*d).isValid());
        window.showNormal();
        QTRY_COMPARE(window.windowStates(), Qt::WindowNoState);
        QCOMPARE(QWK::DrawnBorder::colorFor(*d), QColor(Qt::blue));

        // A system border receives no drawn border.
        guard.config.nextHasSystemBorder = true;
        QVERIFY(!QWK::DrawnBorder::colorFor(*d).isValid());
        guard.config.nextHasSystemBorder = false;
        chrome->setEnabled(false);
        QVERIFY(!QWK::DrawnBorder::colorFor(*d).isValid());
    }

private:
    Q_DISABLE_COPY_MOVE(WindowChromeTest)
};

WindowChromeTest::~WindowChromeTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QGuiApplication, WindowChromeTest>(argc, argv);
}

#include "tst_windowchrome.moc"
