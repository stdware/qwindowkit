/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QAccessible>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>

#include <QWKWidgets/titlebar.h>
#include <QWKWidgets/widgetchrome.h>

#include "../shared/buttonchecks.h"
#include "../shared/fakebackend.h"
#include "../shared/offscreenwarnings.h"
#include "../shared/offscreenmain.h"

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using QWK::TitleBar;
using QWK::WidgetChrome;
using QWK::WindowChrome;

/*
 * Tests of the ready-made title bar: its roles, the title and the icon of the window, the
 * visibility of the buttons, the actions of the buttons and the native button area.
 */
class TitleBarTest final : public QObject {
    Q_OBJECT
public:
    TitleBarTest() = default;
    ~TitleBarTest() override;

private:
    /** @brief Shows a window and returns whether it has been exposed. */
    [[nodiscard]] static bool show(QWidget *window) {
        window->resize(400, 300);
        return QwkTest::showAndWait(window);
    }

    static TitleBar *installTitleBar(QMainWindow &window) {
        const auto titleBar = new TitleBar(&window);
        window.setMenuWidget(titleBar);
        return titleBar;
    }

private Q_SLOTS:
    void initTestCase() {
        QwkTest::dropOffscreenPlatformWarnings();
    }

    void childWidgetsDeclareTheirRoles() {
        QMainWindow window;
        const auto titleBar = installTitleBar(window);
        QCOMPARE(WidgetChrome::role(titleBar), WindowChrome::Caption);
        QCOMPARE(WidgetChrome::role(titleBar->button(WindowChrome::WindowIcon)),
                 WindowChrome::WindowIcon);
        QCOMPARE(WidgetChrome::role(titleBar->button(WindowChrome::Minimize)),
                 WindowChrome::Minimize);
        QCOMPARE(WidgetChrome::role(titleBar->button(WindowChrome::Maximize)),
                 WindowChrome::Maximize);
        QCOMPARE(WidgetChrome::role(titleBar->button(WindowChrome::Close)), WindowChrome::Close);
        QCOMPARE(WidgetChrome::role(titleBar->button(WindowChrome::Help)), WindowChrome::Help);
        QCOMPARE(WidgetChrome::role(titleBar->button(WindowChrome::StayOnTop)),
                 WindowChrome::StayOnTop);
        QCOMPARE(WidgetChrome::role(titleBar->button(WindowChrome::FullScreen)),
                 WindowChrome::FullScreen);
        QCOMPARE(titleBar->button(WindowChrome::StayOnTop)->objectName(),
                 u"qwk-stay-on-top-button"_s);
        QCOMPARE(WidgetChrome::role(titleBar->nativeButtonArea()), WindowChrome::NativeButtonArea);
        QVERIFY(!titleBar->button(WindowChrome::Caption));
        QCOMPARE(titleBar->titleLabel()->objectName(), u"qwk-title-label"_s);
        QCOMPARE(titleBar->button(WindowChrome::Close)->objectName(), u"qwk-close-button"_s);
    }

    void hitTestOfAShownTitleBar() {
        QMainWindow window;
        const auto titleBar = installTitleBar(window);
        const auto chrome = WidgetChrome::of(&window);
        QVERIFY(show(&window));
        const auto close = titleBar->button(WindowChrome::Close);
        const QPoint closeCenter = close->mapTo(&window, close->rect().center());
        QCOMPARE(chrome->roleAt(closeCenter), WindowChrome::Close);
        const auto label = titleBar->titleLabel();
        QCOMPARE(chrome->roleAt(label->mapTo(&window, label->rect().center())),
                 WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({200, 200}), WindowChrome::Interactive);
    }

    void titleFollowsTheWindow() {
        QWidget window;
        auto titleBar = new TitleBar(&window);
        window.setWindowTitle(u"Document[*]"_s);
        QCOMPARE(titleBar->titleLabel()->text(), u"Document"_s);
        window.setWindowModified(true);
        QCOMPARE(titleBar->titleLabel()->text(), u"Document*"_s);
        window.setWindowTitle(u"Other"_s);
        QCOMPARE(titleBar->titleLabel()->text(), u"Other"_s);
        // A pair of placeholders is a literal placeholder, before and after the window exists.
        window.setWindowTitle(u"Doc[*][*] [*]"_s);
        QCOMPARE(titleBar->titleLabel()->text(), u"Doc[*] *"_s);
        QVERIFY(show(&window));
        QCOMPARE(titleBar->titleLabel()->text(), u"Doc[*] *"_s);
        window.setWindowModified(false);
        QCOMPARE(titleBar->titleLabel()->text(), u"Doc[*] "_s);

        QPixmap pixmap(16, 16);
        pixmap.fill(Qt::red);
        window.setWindowIcon(QIcon(pixmap));
        const auto icon = titleBar->button(WindowChrome::WindowIcon);
        QVERIFY(!icon->icon().isNull());
        pixmap.fill(Qt::blue);
        const QIcon custom(pixmap);
        icon->setIcon(custom);
        window.setWindowTitle(u"Renamed"_s);
        QCOMPARE(icon->icon().cacheKey(), custom.cacheKey());
    }

    void plainTextAndAccessibleButtons() {
        QMainWindow window;
        window.setWindowTitle(u"<b>Document</b>"_s);
        const auto bar = new TitleBar(&window);
        window.setMenuWidget(bar);
        const auto chrome = WidgetChrome::of(&window);
        QVERIFY(show(&window));
        QCOMPARE(bar->titleLabel()->textFormat(), Qt::PlainText);
        QCOMPARE(bar->titleLabel()->text(), window.windowTitle());
        const auto close = bar->button(WindowChrome::Close);
        QVERIFY(!close->accessibleName().isEmpty());
        QVERIFY(close->focusPolicy() & Qt::TabFocus);
        QSignalSpy spy(chrome, &WindowChrome::buttonActivated);
        chrome->setButtonHandler(WindowChrome::Close, [](auto) {});
        QwkTest::checkButtonKeys(close, spy);
        // A release without a preceding press emits no clicked() signal.
        QMouseEvent release(QEvent::MouseButtonRelease, QPointF(), QPointF(), Qt::LeftButton,
                            Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(close, &release);
        close->click();
        QCOMPARE(spy.size(), 1);
        chrome->setEnabled(false);
        QVERIFY(!close->isEnabled());
        close->click();
        QCOMPARE(spy.size(), 1);
        chrome->resetEnabled();
        close->click();
        QCOMPARE(spy.size(), 2);
    }

    void focusTraversalSkipsUnavailableButtons() {
        QMainWindow window;
        const auto bar = installTitleBar(window);
        QVERIFY(WidgetChrome::of(&window));
        QVERIFY(show(&window));
        const auto minimize = bar->button(WindowChrome::Minimize);
        const auto maximize = bar->button(WindowChrome::Maximize);
        const auto close = bar->button(WindowChrome::Close);
        minimize->setFocus();
        QTRY_VERIFY(minimize->hasFocus());
        QTest::keyClick(minimize, Qt::Key_Tab);
        QCOMPARE(window.focusWidget(), maximize);
        QTest::keyClick(maximize, Qt::Key_Tab);
        QCOMPARE(window.focusWidget(), close);
        maximize->setDisabled(true);
        QTest::keyClick(close, Qt::Key_Tab, Qt::ShiftModifier);
        QCOMPARE(window.focusWidget(), minimize);
        maximize->setEnabled(true);
        maximize->hide();
        QTest::keyClick(minimize, Qt::Key_Tab);
        QCOMPARE(window.focusWidget(), close);
    }

    void buttonsFollowTheWindowFlags() {
        QDialog dialog;
        auto titleBar = new TitleBar(&dialog);
        QVERIFY(show(&dialog));
        // A dialog has a close button but no minimize and maximize buttons.
        QVERIFY(titleBar->button(WindowChrome::Close)->isVisible());
        QVERIFY(!titleBar->button(WindowChrome::Minimize)->isVisible());
        QVERIFY(!titleBar->button(WindowChrome::Maximize)->isVisible());

        QMainWindow window;
        auto mainTitleBar = new TitleBar(&window);
        window.setMenuWidget(mainTitleBar);
        QVERIFY(show(&window));
        QVERIFY(mainTitleBar->button(WindowChrome::Minimize)->isVisible());
        QVERIFY(mainTitleBar->button(WindowChrome::Maximize)->isVisible());
        QVERIFY(mainTitleBar->button(WindowChrome::Close)->isVisible());
        // The default decorations include neither a help nor a full screen button.
        QVERIFY(!mainTitleBar->button(WindowChrome::Help)->isVisible());
        QVERIFY(!mainTitleBar->button(WindowChrome::FullScreen)->isVisible());
        QVERIFY(!mainTitleBar->button(WindowChrome::StayOnTop)->isVisible());
        // The offscreen platform has no native buttons.
        QVERIFY(!mainTitleBar->nativeButtonArea()->isVisible());

        QWidget helpWindow(nullptr,
                           Qt::Window | Qt::WindowTitleHint | Qt::WindowContextHelpButtonHint);
        auto helpTitleBar = new TitleBar(&helpWindow);
        QVERIFY(show(&helpWindow));
        QVERIFY(helpTitleBar->button(WindowChrome::Help)->isVisible());
        QVERIFY(!helpTitleBar->button(WindowChrome::Minimize)->isVisible());
        QVERIFY(!helpTitleBar->isStayOnTopButtonVisible());
        QVERIFY(!helpTitleBar->isFullScreenButtonVisible());
        helpTitleBar->setStayOnTopButtonVisible(true);
        helpTitleBar->setFullScreenButtonVisible(true);
        QVERIFY(helpTitleBar->isStayOnTopButtonVisible());
        QVERIFY(helpTitleBar->isFullScreenButtonVisible());
        QVERIFY(helpTitleBar->button(WindowChrome::StayOnTop)->isVisible());
        QVERIFY(helpTitleBar->button(WindowChrome::FullScreen)->isVisible());
    }

    void buttonsActOnTheWindow() {
        QMainWindow window;
        const auto titleBar = installTitleBar(window);
        WidgetChrome::of(&window);
        QVERIFY(show(&window));
        const auto maximize = titleBar->button(WindowChrome::Maximize);
        const auto fullScreen = titleBar->button(WindowChrome::FullScreen);
        for (const auto button : {maximize, fullScreen}) {
            QVERIFY(!button->isCheckable());
#if QT_CONFIG(accessibility)
            const auto accessible = QAccessible::queryAccessibleInterface(button);
            QVERIFY(accessible);
            QCOMPARE(accessible->role(), QAccessible::Button);
#endif
        }
        const auto maximizeName = maximize->accessibleName();
        maximize->click();
        QTRY_VERIFY(window.isMaximized());
        QTRY_VERIFY(maximize->accessibleName() != maximizeName);
        maximize->click();
        QTRY_VERIFY(!window.isMaximized());
        QTRY_COMPARE(maximize->accessibleName(), maximizeName);

        titleBar->button(WindowChrome::Minimize)->click();
        QTRY_VERIFY(window.isMinimized());
        window.showNormal();

        const auto fullScreenName = fullScreen->accessibleName();
        fullScreen->click();
        QTRY_VERIFY(window.isFullScreen());
        QTRY_VERIFY(fullScreen->accessibleName() != fullScreenName);
        fullScreen->click();
        QTRY_VERIFY(!window.isFullScreen());
        QTRY_COMPARE(fullScreen->accessibleName(), fullScreenName);

        const auto stayOnTop = titleBar->button(WindowChrome::StayOnTop);
        stayOnTop->click();
        QTRY_VERIFY(window.windowFlags() & Qt::WindowStaysOnTopHint);
        QTRY_VERIFY(stayOnTop->isChecked());
        stayOnTop->click();
        QTRY_VERIFY(!(window.windowFlags() & Qt::WindowStaysOnTopHint));
        QTRY_VERIFY(!stayOnTop->isChecked());
        WidgetChrome::find(&window)->performDefaultButtonAction(WindowChrome::StayOnTop);
        QVERIFY(stayOnTop->isChecked());
        WidgetChrome::find(&window)->performDefaultButtonAction(WindowChrome::StayOnTop);
        QVERIFY(!stayOnTop->isChecked());
        // A handler can decline the change. No transient toggle may reach accessibility clients.
        QSignalSpy toggled(stayOnTop, &QAbstractButton::toggled);
        WidgetChrome::find(&window)->setButtonHandler(WindowChrome::StayOnTop, [](auto) {});
        stayOnTop->click();
        QCOMPARE(toggled.size(), 0);

        titleBar->button(WindowChrome::Close)->click();
        QTRY_VERIFY(!window.isVisible());
    }

    void mouseClickActsOnce() {
        QMainWindow window;
        const auto titleBar = installTitleBar(window);
        const auto chrome = WidgetChrome::of(&window);
        QVERIFY(show(&window));
        QSignalSpy activated(chrome, &WindowChrome::buttonActivated);
        const auto maximize = titleBar->button(WindowChrome::Maximize);
        QTest::mouseClick(window.windowHandle(), Qt::LeftButton, {},
                          maximize->mapTo(&window, maximize->rect().center()));
        QTRY_VERIFY(window.isMaximized());
        // A second activation would restore the window.
        QTest::qWait(50);
        QCOMPARE(activated.size(), 1);
        QVERIFY(window.isMaximized());
    }

    void menuReplacementDuringDestruction() {
        TitleBar bar;
        auto old = new QWidget;
        bar.setMenuWidget(old);
        auto replacement = new QWidget(&bar);
        connect(old, &QObject::destroyed, &bar, [&] { bar.setMenuWidget(replacement); });
        bar.resetMenuWidget();
        QCOMPARE(bar.menuWidget(), replacement);
    }

    void menuWidgetIsInteractive() {
        QMainWindow window;
        auto titleBar = new TitleBar(&window);
        auto menuBar = new QMenuBar();
        titleBar->setMenuWidget(menuBar);
        QCOMPARE(titleBar->menuWidget(), menuBar);
        QCOMPARE(menuBar->parentWidget(), titleBar);
        QCOMPARE(WidgetChrome::role(menuBar), WindowChrome::Interactive);

        const QPointer<QMenuBar> guard(menuBar);
        titleBar->resetMenuWidget();
        QVERIFY(!guard);
        QVERIFY(!titleBar->menuWidget());
    }

    /**
     * @brief Checks the documented use of the menu bar of a QMainWindow: the title bar takes the
     *        menu bar before it replaces the menu bar as the menu widget of the window.
     */
    void keepsTheMenuBarOfAMainWindow() {
        QMainWindow window;
        auto titleBar = new TitleBar(&window);
        const QPointer<QMenuBar> menuBar = window.menuBar();
        titleBar->setMenuWidget(menuBar);
        window.setMenuWidget(titleBar);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(menuBar);
        QCOMPARE(titleBar->menuWidget(), menuBar.data());
        QCOMPARE(window.menuWidget(), titleBar);
    }

    void nativeButtonsReplaceTheOwnButtons() {
        // The fake backend provides native buttons.
        QwkTest::FakeBackendGuard guard;
        QMainWindow window;
        const auto titleBar = installTitleBar(window);
        const auto chrome = WidgetChrome::of(&window);
        QVERIFY(show(&window));
        QTRY_VERIFY(titleBar->nativeButtonArea()->isVisible());
        QVERIFY(!titleBar->button(WindowChrome::WindowIcon)->isVisible());
        QwkTest::checkNativeButtons(chrome, titleBar->nativeButtonArea(),
                                    titleBar->button(WindowChrome::Close));
        chrome->setEnabled(false);
        delete chrome;
    }

    void chromeCreatedAfterTheTitleBarIsFound() {
        QwkTest::FakeBackendGuard guard;
        QMainWindow window;
        const auto titleBar = installTitleBar(window);
        QVERIFY(show(&window));
        QVERIFY(!titleBar->nativeButtonArea()->isVisible());
        const auto chrome = WidgetChrome::of(&window);
        QTRY_VERIFY(titleBar->nativeButtonArea()->isVisible());
        delete chrome;
    }

    void reparentedTitleBarFollowsTheNewWindow() {
        QWidget first;
        QWidget second;
        first.setWindowTitle(u"First"_s);
        second.setWindowTitle(u"Second"_s);
        auto titleBar = new TitleBar(&first);
        QCOMPARE(titleBar->titleLabel()->text(), u"First"_s);
        titleBar->setParent(&second);
        QCOMPARE(titleBar->titleLabel()->text(), u"Second"_s);
        first.setWindowTitle(u"Changed"_s);
        QCOMPARE(titleBar->titleLabel()->text(), u"Second"_s);
    }

    /**
     * @brief Checks a button handler that destroys the window within a click without a mouse
     *        release, which runs the handler within the click.
     */
    void handlerDestroysTheWindowWithinAClick() {
        const auto window = new QMainWindow;
        const QPointer<QMainWindow> windowGuard(window);
        auto titleBar = new TitleBar(window);
        window->setMenuWidget(titleBar);
        WidgetChrome::of(window)->setButtonHandler(
            WindowChrome::Close, [window](WindowChrome::ButtonActivation) { delete window; });
        QVERIFY(show(window));
        titleBar->button(WindowChrome::Close)->click();
        QVERIFY(!windowGuard);
    }

    void propertiesNotifyTheirChanges() {
        TitleBar titleBar;
        QSignalSpy menuChanges(&titleBar, &TitleBar::menuWidgetChanged);
        QSignalSpy stayOnTopChanges(&titleBar, &TitleBar::stayOnTopButtonVisibleChanged);
        QSignalSpy fullScreenChanges(&titleBar, &TitleBar::fullScreenButtonVisibleChanged);
        const auto menu = new QWidget;
        titleBar.setMenuWidget(menu);
        titleBar.setMenuWidget(menu);
        QCOMPARE(menuChanges.size(), 1);
        QCOMPARE(menuChanges.at(0).at(0).value<QWidget *>(), menu);
        delete menu;
        QCOMPARE(menuChanges.size(), 2);
        QCOMPARE(menuChanges.at(1).at(0).value<QWidget *>(), nullptr);
        QCOMPARE(titleBar.menuWidget(), nullptr);
        titleBar.setStayOnTopButtonVisible(true);
        titleBar.setStayOnTopButtonVisible(true);
        QCOMPARE(stayOnTopChanges.size(), 1);
        titleBar.setFullScreenButtonVisible(true);
        QCOMPARE(fullScreenChanges.size(), 1);
        QCOMPARE(fullScreenChanges.at(0).at(0).toBool(), true);

        const QPointer<QWidget> replacement = new QWidget;
        titleBar.setMenuWidget(replacement);
        const auto &meta = TitleBar::staticMetaObject;
        for (int i = meta.propertyOffset(); i < meta.propertyCount(); ++i) {
            const auto property = meta.property(i);
            QVERIFY2(property.isResettable(), property.name());
            QVERIFY(property.reset(&titleBar));
            QVERIFY(property.reset(&titleBar));
        }
        QVERIFY(!replacement);
        QVERIFY(!titleBar.menuWidget());
        QVERIFY(!titleBar.isStayOnTopButtonVisible());
        QVERIFY(!titleBar.isFullScreenButtonVisible());
        QCOMPARE(menuChanges.size(), 4);
        QCOMPARE(stayOnTopChanges.size(), 2);
        QCOMPARE(fullScreenChanges.size(), 2);
    }

    void standaloneTitleBarHasNoWindow() {
        TitleBar titleBar;
        QVERIFY(titleBar.titleLabel()->text().isEmpty());
        titleBar.button(WindowChrome::Close)->click();
    }

private:
    Q_DISABLE_COPY_MOVE(TitleBarTest)
};

TitleBarTest::~TitleBarTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QApplication, TitleBarTest>(argc, argv);
}

#include "tst_titlebar.moc"
