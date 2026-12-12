/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QHash>
#include <QtGui/QCloseEvent>
#include <QtGui/QStyleHints>
#include <QtGui/QWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QWhatsThis>

#include <QWKWidgets/widgetchrome.h>

#include <memory>

#include "../shared/fakebackend.h"
#include "../shared/offscreenwarnings.h"
#include "../shared/offscreenmain.h"

#include "../shared/windowexposure.h"

using QWK::WidgetChrome;
using QWK::WindowChrome;
using QwkTest::FakeBackendGuard;

/** @brief Window that records its close events. */
class CloseRecorder final : public QWidget {
    Q_OBJECT
public:
    CloseRecorder() = default;
    ~CloseRecorder() override;

    int closeEvents = 0;
    bool spontaneous = false;

protected:
    void closeEvent(QCloseEvent *event) override {
        ++closeEvents;
        spontaneous = event->spontaneous();
        QWidget::closeEvent(event);
    }

private:
    Q_DISABLE_COPY_MOVE(CloseRecorder)
};

CloseRecorder::~CloseRecorder() = default;

/*
 * Window with one button of 40 pixels for every system button role, in a row at the top. The
 * buttons have no connections of their own, therefore every action comes from the window chrome.
 */
class ButtonWindow final {
public:
    ButtonWindow() {
        window = std::make_unique<CloseRecorder>();
        const auto layout = new QHBoxLayout(window.get());
        layout->setContentsMargins({});
        layout->setSpacing(0);
        for (const auto role : roles) {
            const auto button = new QToolButton(window.get());
            button->setFixedSize(40, 30);
            WidgetChrome::setRole(button, role);
            layout->addWidget(button, 0, Qt::AlignTop);
            buttons.insert(role, button);
        }
        layout->addStretch();
        chrome = WidgetChrome::of(window.get());
        window->resize(400, 200);
    }

    [[nodiscard]] bool show() {
        return QwkTest::showAndWait(window.get());
    }

    [[nodiscard]] bool showMaximized() {
        if (!show())
            return false;
        window->showMaximized();
        return QTest::qWaitFor([this] { return window->isMaximized(); });
    }

    [[nodiscard]] QPoint center(WindowChrome::Role role) const {
        const auto button = buttons.value(role);
        return button->mapTo(window.get(), button->rect().center());
    }

    void click(WindowChrome::Role role) const {
        QTest::mouseClick(window->windowHandle(), Qt::LeftButton, {}, center(role));
    }

    void doubleClick(WindowChrome::Role role) const {
        QTest::mouseDClick(window->windowHandle(), Qt::LeftButton, {}, center(role));
    }

    static constexpr WindowChrome::Role roles[] = {
        WindowChrome::WindowIcon, WindowChrome::Help,     WindowChrome::StayOnTop,
        WindowChrome::Minimize,   WindowChrome::Maximize, WindowChrome::FullScreen,
        WindowChrome::Close,
    };

    // The backend must outlive the window, including destruction after a failed assertion.
    FakeBackendGuard guard;
    std::unique_ptr<CloseRecorder> window;
    QHash<WindowChrome::Role, QToolButton *> buttons;
    WindowChrome *chrome = nullptr;

private:
    Q_DISABLE_COPY_MOVE(ButtonWindow)
};

/** @brief Shared event filter that consumes every mouse release. */
class ReleaseConsumer final : public QWK::SharedEventFilter {
public:
    ReleaseConsumer() = default;
    ~ReleaseConsumer() override;

protected:
    bool sharedEventFilter(QObject *, QEvent *event) override {
        return event->type() == QEvent::MouseButtonRelease;
    }

private:
    Q_DISABLE_COPY_MOVE(ReleaseConsumer)
};

ReleaseConsumer::~ReleaseConsumer() = default;

/** @brief Waits longer than the double-click interval, after which a click on the icon acts. */
static void waitForTheDoubleClickInterval() {
    QTest::qWait(QGuiApplication::styleHints()->mouseDoubleClickInterval() + 100);
}

/*
 * Tests of the system buttons: the recognition of a click on an item with a system button role,
 * the default action of every role, the double click of the window icon and the button handlers.
 */
class SystemButtonsTest final : public QObject {
    Q_OBJECT
public:
    SystemButtonsTest() = default;
    ~SystemButtonsTest() override;

private Q_SLOTS:
    void initTestCase() {
        QwkTest::dropOffscreenPlatformWarnings();
    }

    /**
     * @brief Checks that a release that a filter of the backend consumes ends the press, so that
     *        a later release without a press activates no button.
     */
    void consumedReleaseEndsThePress() {
        ButtonWindow w;
        QVERIFY(w.show());
        const auto backend = w.guard.log.lastAttached;
        QVERIFY(backend);
        QSignalSpy activations(w.chrome, &WindowChrome::buttonActivated);
        ReleaseConsumer consumer;
        const auto window = w.window->windowHandle();
        QTest::mousePress(window, Qt::LeftButton, {}, w.center(WindowChrome::Minimize));
        backend->installSharedEventFilter(&consumer);
        QTest::mouseRelease(window, Qt::LeftButton, {}, w.center(WindowChrome::Minimize));
        backend->removeSharedEventFilter(&consumer);
        QTest::mouseRelease(window, Qt::LeftButton, {}, w.center(WindowChrome::Minimize));
        QCoreApplication::processEvents();
        QCOMPARE(activations.size(), 0);
        QVERIFY(!w.window->isMinimized());
    }

    void minimizeKeepsTheMaximizedState() {
        ButtonWindow w;
        QVERIFY(w.showMaximized());
        w.click(WindowChrome::Minimize);
        QTRY_VERIFY(w.window->windowState() & Qt::WindowMinimized);
        QVERIFY(w.window->windowState() & Qt::WindowMaximized);
    }

    void maximizeTogglesTheMaximizedState() {
        ButtonWindow w;
        QVERIFY(w.show());
        w.click(WindowChrome::Maximize);
        QTRY_VERIFY(w.window->isMaximized());
        w.click(WindowChrome::Maximize);
        QTRY_VERIFY(!w.window->isMaximized());
    }

    void maximizeIgnoresAFixedSize() {
        ButtonWindow w;
        w.window->setFixedSize(400, 200);
        QVERIFY(w.show());
        QSignalSpy activated(w.chrome, &WindowChrome::buttonActivated);
        w.click(WindowChrome::Maximize);
        QTRY_COMPARE(activated.size(), 1);
        QVERIFY(!w.window->isMaximized());
    }

    void fullScreenTogglesAndKeepsTheMaximizedState() {
        ButtonWindow w;
        QVERIFY(w.showMaximized());
        w.click(WindowChrome::FullScreen);
        QTRY_VERIFY(w.window->isFullScreen());
        w.click(WindowChrome::FullScreen);
        QTRY_VERIFY(!w.window->isFullScreen());
        QVERIFY(w.window->isMaximized());
    }

    void stayOnTopTogglesTheFlagWithoutHiding() {
        ButtonWindow w;
        QVERIFY(w.show());
        const QWindow *handle = w.window->windowHandle();
        QSignalSpy activated(w.chrome, &WindowChrome::buttonActivated);
        w.click(WindowChrome::StayOnTop);
        QTRY_COMPARE(activated.size(), 1);
        QVERIFY(w.window->windowFlags() & Qt::WindowStaysOnTopHint);
        QVERIFY(handle->flags() & Qt::WindowStaysOnTopHint);
        QVERIFY(w.window->isVisible());
        QCOMPARE(w.window->windowHandle(), handle);
        w.click(WindowChrome::StayOnTop);
        QTRY_COMPARE(activated.size(), 2);
        QVERIFY(!(w.window->windowFlags() & Qt::WindowStaysOnTopHint));
        QVERIFY(!(handle->flags() & Qt::WindowStaysOnTopHint));
    }

    void closeSendsASpontaneousCloseEvent() {
        ButtonWindow w;
        QVERIFY(w.show());
        w.click(WindowChrome::Close);
        QTRY_COMPARE(w.window->closeEvents, 1);
        QVERIFY(w.window->spontaneous);
        QVERIFY(!w.window->isVisible());
    }

    void closeIsRejectedWhileAModalWindowBlocks() {
        ButtonWindow w;
        QVERIFY(w.show());
        QWidget modal;
        modal.setWindowModality(Qt::ApplicationModal);
        QVERIFY(QwkTest::showAndWait(&modal));
        w.chrome->activateButton(WindowChrome::Close);
        QCOMPARE(w.window->closeEvents, 0);
        QVERIFY(w.window->isVisible());
        modal.close();
        w.chrome->activateButton(WindowChrome::Close);
        QCOMPARE(w.window->closeEvents, 1);
    }

    void helpEntersTheWhatsThisMode() {
        ButtonWindow w;
        QVERIFY(w.show());
        QVERIFY(!QWhatsThis::inWhatsThisMode());
        w.click(WindowChrome::Help);
        QTRY_VERIFY(QWhatsThis::inWhatsThisMode());
        QWhatsThis::leaveWhatsThisMode();
    }

    void windowIconClickOpensTheSystemMenuBelowTheIcon() {
        ButtonWindow w;
        QVERIFY(w.show());
        w.click(WindowChrome::WindowIcon);
        // The click acts only after the double-click interval.
        QVERIFY(w.guard.log.menus.isEmpty());
        QTRY_COMPARE(w.guard.log.menus.size(), 1);
        const auto icon = w.buttons.value(WindowChrome::WindowIcon);
        QCOMPARE(w.guard.log.menus.first(), icon->mapToGlobal(QPoint(0, icon->height())));
        QCOMPARE(w.window->closeEvents, 0);
    }

    void windowIconDoubleClickClosesWithoutTheMenu() {
        ButtonWindow w;
        QVERIFY(w.show());
        w.doubleClick(WindowChrome::WindowIcon);
        QTRY_COMPARE(w.window->closeEvents, 1);
        waitForTheDoubleClickInterval();
        QVERIFY(w.guard.log.menus.isEmpty());
        QCOMPARE(w.window->closeEvents, 1);
    }

    void pressAndReleaseOnDifferentRolesIsNoClick() {
        ButtonWindow w;
        QVERIFY(w.show());
        QSignalSpy activated(w.chrome, &WindowChrome::buttonActivated);
        const auto handle = w.window->windowHandle();
        QTest::mousePress(handle, Qt::LeftButton, {}, w.center(WindowChrome::Minimize));
        QTest::mouseRelease(handle, Qt::LeftButton, {}, w.center(WindowChrome::Maximize));
        QTest::mouseClick(handle, Qt::RightButton, {}, w.center(WindowChrome::Close));
        QTest::mouseClick(handle, Qt::LeftButton, {}, {300, 100});
        QTest::qWait(50);
        QCOMPARE(activated.size(), 0);
        QCOMPARE(w.window->windowState(), Qt::WindowNoState);
        QVERIFY(w.window->isVisible());
    }

    void automaticInputRequiresEnabledChrome() {
        ButtonWindow w;
        QVERIFY(w.show());
        QSignalSpy spy(w.chrome, &WindowChrome::buttonActivated);
        w.chrome->setEnabled(false);
        w.click(WindowChrome::Close);
        QCoreApplication::processEvents();
        QCOMPARE(spy.size(), 0);
        QVERIFY(w.window->isVisible());
        w.chrome->activateButton(WindowChrome::Close);
        QCOMPARE(spy.size(), 1);
        QCOMPARE(w.window->closeEvents, 1);
    }

    void pendingInputEndsWithTheAttachment() {
        FakeBackendGuard guard;
        QWindow window;
        window.resize(400, 200);
        auto chrome = WindowChrome::of(&window);
        chrome->setHitTestFunction([](QPoint) { return WindowChrome::Close; });
        QVERIFY(QwkTest::showAndWait(&window));
        int calls = 0;
        chrome->setButtonHandler(WindowChrome::Close, [&](auto) { ++calls; });
        const auto send = [&](QEvent::Type type) {
            QPoint pos(120, 60);
            QMouseEvent event(type, pos, pos, window.mapToGlobal(pos), Qt::LeftButton,
                              type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, {});
            QCoreApplication::sendEvent(&window, &event);
        };
        for (int transition = 0; transition < 3; ++transition) {
            send(QEvent::MouseButtonPress);
            if (transition != 2)
                send(QEvent::MouseButtonRelease);
            QCOMPARE(calls, 0);
            if (transition == 1) {
                window.destroy();
                QVERIFY(QwkTest::showAndWait(&window));
            } else {
                chrome->setEnabled(false);
                chrome->resetEnabled();
            }
            if (transition == 2)
                send(QEvent::MouseButtonRelease);
            QCoreApplication::processEvents();
            QCOMPARE(calls, 0);
        }
        QTest::mouseClick(&window, Qt::LeftButton, {}, QPoint(120, 60));
        QTRY_COMPARE(calls, 1);
    }

    void pendingIconClickEndsOnDisable() {
        ButtonWindow w;
        QVERIFY(w.show());
        QSignalSpy spy(w.chrome, &WindowChrome::buttonActivated);
        w.click(WindowChrome::WindowIcon);
        w.chrome->setEnabled(false);
        w.chrome->resetEnabled();
        waitForTheDoubleClickInterval();
        QCOMPARE(spy.size(), 0);
        QVERIFY(w.guard.log.menus.isEmpty());
        const auto target = w.window->windowHandle();
        const auto point = w.center(WindowChrome::WindowIcon);
        QTest::mousePress(target, Qt::LeftButton, {}, point);
        QMouseEvent second(QEvent::MouseButtonDblClick, point, point, target->mapToGlobal(point),
                           Qt::LeftButton, Qt::LeftButton, {});
        QCoreApplication::sendEvent(target, &second);
        QTest::mouseRelease(target, Qt::LeftButton, {}, point);
        QCoreApplication::processEvents();
        QVERIFY(spy.isEmpty());
    }

    void disabledAndHiddenButtonsHaveNoAction() {
        ButtonWindow w;
        QVERIFY(w.show());
        QSignalSpy activated(w.chrome, &WindowChrome::buttonActivated);
        w.buttons.value(WindowChrome::Minimize)->setEnabled(false);
        const QPoint closeCenter = w.center(WindowChrome::Close);
        w.buttons.value(WindowChrome::Close)->hide();
        w.click(WindowChrome::Minimize);
        QTest::mouseClick(w.window->windowHandle(), Qt::LeftButton, {}, closeCenter);
        QTest::qWait(50);
        QCOMPARE(activated.size(), 0);
        QVERIFY(w.window->isVisible());
        QVERIFY(!w.window->isMinimized());
    }

    void handlerReplacesTheDefaultAction() {
        ButtonWindow w;
        QVERIFY(w.show());
        QList<WindowChrome::ButtonActivation> calls;
        w.chrome->setButtonHandler(
            WindowChrome::Minimize,
            [&calls](WindowChrome::ButtonActivation activation) { calls.append(activation); });
        QVERIFY(w.chrome->buttonHandler(WindowChrome::Minimize));
        QSignalSpy activated(w.chrome, &WindowChrome::buttonActivated);
        w.click(WindowChrome::Minimize);
        QTRY_COMPARE(activated.size(), 1);
        QCOMPARE(calls, QList<WindowChrome::ButtonActivation>{WindowChrome::Click});
        QCOMPARE(activated.first().at(0).value<WindowChrome::Role>(), WindowChrome::Minimize);
        QVERIFY(!w.window->isMinimized());

        w.chrome->setButtonHandler(WindowChrome::Minimize, {});
        QVERIFY(!w.chrome->buttonHandler(WindowChrome::Minimize));
        w.click(WindowChrome::Minimize);
        QTRY_VERIFY(w.window->isMinimized());
        QCOMPARE(calls.size(), 1);
    }

    void handlerOfTheIconReceivesClicksAndDoubleClicks() {
        ButtonWindow w;
        QVERIFY(w.show());
        QList<WindowChrome::ButtonActivation> calls;
        w.chrome->setButtonHandler(
            WindowChrome::WindowIcon,
            [&calls](WindowChrome::ButtonActivation activation) { calls.append(activation); });
        w.doubleClick(WindowChrome::WindowIcon);
        QTRY_COMPARE(calls.size(), 1);
        waitForTheDoubleClickInterval();
        QCOMPARE(calls, QList<WindowChrome::ButtonActivation>{WindowChrome::DoubleClick});

        w.click(WindowChrome::WindowIcon);
        QTRY_COMPARE(calls.size(), 2);
        QCOMPARE(calls.last(), WindowChrome::Click);
        QVERIFY(w.guard.log.menus.isEmpty());
        QCOMPARE(w.window->closeEvents, 0);
    }

    void handlerCanPerformTheDefaultAction() {
        ButtonWindow w;
        QVERIFY(w.show());
        int calls = 0;
        const auto chrome = w.chrome;
        chrome->setButtonHandler(
            WindowChrome::Maximize, [&calls, chrome](WindowChrome::ButtonActivation activation) {
                ++calls;
                chrome->performDefaultButtonAction(WindowChrome::Maximize, activation);
            });
        w.click(WindowChrome::Maximize);
        QTRY_VERIFY(w.window->isMaximized());
        QCOMPARE(calls, 1);
    }

    void handlerCanDestroyTheWindow() {
        ButtonWindow w;
        QVERIFY(w.show());
        w.chrome->setButtonHandler(WindowChrome::Close,
                                   [&w](WindowChrome::ButtonActivation) { w.window.reset(); });
        const QPoint closeCenter = w.center(WindowChrome::Close);
        QTest::mouseClick(w.window->windowHandle(), Qt::LeftButton, {}, closeCenter);
        QTRY_VERIFY(!w.window);
    }

    void otherRolesHaveNoButtonAction() {
        ButtonWindow w;
        QVERIFY(w.show());
        QSignalSpy activated(w.chrome, &WindowChrome::buttonActivated);
        for (const auto role : {WindowChrome::NoRole, WindowChrome::Caption,
                                WindowChrome::Interactive, WindowChrome::NativeButtonArea}) {
            w.chrome->setButtonHandler(role, [](WindowChrome::ButtonActivation) {});
            QVERIFY(!w.chrome->buttonHandler(role));
            w.chrome->activateButton(role);
            w.chrome->performDefaultButtonAction(role);
        }
        QCOMPARE(activated.size(), 0);
        QCOMPARE(w.window->windowState(), Qt::WindowNoState);
        QVERIFY(w.window->isVisible());
    }

    void activateButtonActsWithoutInput() {
        ButtonWindow w;
        QVERIFY(w.show());
        QSignalSpy activated(w.chrome, &WindowChrome::buttonActivated);
        w.chrome->activateButton(WindowChrome::FullScreen);
        QVERIFY(w.window->windowState() & Qt::WindowFullScreen);
        QCOMPARE(activated.size(), 1);
        QCOMPARE(activated.first().at(1).value<WindowChrome::ButtonActivation>(),
                 WindowChrome::Click);
        // Without an item with the role, the system menu opens at the top left corner.
        w.buttons.value(WindowChrome::WindowIcon)->hide();
        w.chrome->activateButton(WindowChrome::WindowIcon);
        QCOMPARE(w.guard.log.menus, QList<QPoint>{w.window->mapToGlobal(QPoint())});
    }

    void hitTestFunctionRolesAreButtons() {
        ButtonWindow w;
        w.chrome->setHitTestFunction([](QPoint pos) {
            return pos.y() > 150 ? WindowChrome::Maximize : WindowChrome::NoRole;
        });
        QVERIFY(w.show());
        QTest::mouseClick(w.window->windowHandle(), Qt::LeftButton, {}, {200, 180});
        QTRY_VERIFY(w.window->isMaximized());
    }

private:
    Q_DISABLE_COPY_MOVE(SystemButtonsTest)
};

SystemButtonsTest::~SystemButtonsTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QApplication, SystemButtonsTest>(argc, argv);
}

#include "tst_systembuttons.moc"
