/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QWindow>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <QWKWidgets/widgetchrome.h>

#include <memory>

#include "../shared/offscreenwarnings.h"

#include "../shared/destroyablewidget.h"
#include "../shared/chromelifetime.h"
#include "../shared/offscreenmain.h"

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using QWK::WidgetChrome;
using QWK::WindowChrome;
using QwkTest::FakeBackendGuard;

using QwkTest::DestroyableWidget;

/*
 * Window with a title bar of 30 pixels at the top: a caption with a menu, a close button and a
 * native button area, and a content widget below.
 */
struct TitleBarWindow final {
    TitleBarWindow() {
        window.resize(400, 300);
        titleBar = new QWidget(&window);
        titleBar->setGeometry(0, 0, 400, 30);
        menu = new QWidget(titleBar);
        menu->setGeometry(40, 0, 60, 30);
        nativeArea = new QWidget(titleBar);
        nativeArea->setGeometry(0, 0, 40, 30);
        close = new QPushButton(titleBar);
        close->setGeometry(360, 0, 40, 30);
        content = new QWidget(&window);
        content->setGeometry(0, 30, 400, 270);
    }

    DestroyableWidget window;
    QWidget *titleBar;
    QWidget *menu;
    QWidget *nativeArea;
    QPushButton *close;
    QWidget *content;
};

/*
 * Tests of the window chrome of a QWidget with the fake backend: the window of a widget, the
 * window flags of a visible window, the recreation of the native window, the role property and
 * the hit test along the widget tree.
 */
class WidgetChromeTest final : public QObject {
    Q_OBJECT
public:
    WidgetChromeTest() = default;
    ~WidgetChromeTest() override;

private Q_SLOTS:
    void initTestCase() {
        QwkTest::dropOffscreenPlatformWarnings();
    }

    void ofReturnsTheChromeOfTheWindow() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        const auto chrome = WidgetChrome::of(w.close);
        QVERIFY(chrome);
        QCOMPARE(chrome->widget(), &w.window);
        QCOMPARE(chrome->parent(), &w.window);
        QCOMPARE(WidgetChrome::of(&w.window), chrome);
        QCOMPARE(WidgetChrome::find(w.menu), chrome);
        QVERIFY(!WidgetChrome::of(nullptr));
        QVERIFY(w.window.testAttribute(Qt::WA_DontCreateNativeAncestors));
        QVERIFY(w.window.windowFlags() & Qt::FramelessWindowHint);
    }

    void windowOfTheWidgetResolvesToTheWidgetChrome() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        w.window.winId();
        QVERIFY(w.window.windowHandle());
        QVERIFY(!WindowChrome::find(w.window.windowHandle()));
        const auto chrome = WindowChrome::of(w.window.windowHandle());
        QVERIFY(qobject_cast<WidgetChrome *>(chrome));
        QCOMPARE(chrome, WidgetChrome::find(&w.window));
        QCOMPARE(chrome->window(), w.window.windowHandle());
        QCOMPARE(guard.log.attached, 1);
    }

    void chromeOfAVisibleWindowKeepsItVisible() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        QVERIFY(QwkTest::showAndWait(&w.window));
        const auto handle = w.window.windowHandle();
        const auto chrome = WidgetChrome::of(&w.window);
        QVERIFY(w.window.isVisible());
        QCOMPARE(w.window.windowHandle(), handle);
        QVERIFY(handle->flags() & Qt::FramelessWindowHint);
        QVERIFY(w.window.windowFlags() & Qt::FramelessWindowHint);
        QCOMPARE(guard.log.attached, 1);

        delete chrome;
        QVERIFY(w.window.isVisible());
        QVERIFY(!(handle->flags() & Qt::FramelessWindowHint));
        QVERIFY(!(w.window.windowFlags() & Qt::FramelessWindowHint));
    }

    void recreatedNativeWindowIsAttachedAgain() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::of(&w.window);
        QVERIFY(QwkTest::showAndWait(&w.window));
        QCOMPARE(guard.log.attached, 1);

        // QWidget::destroy() destroys the native window, and show() creates a new one.
        w.window.hide();
        w.window.destroy();
        QCOMPARE(guard.log.detached, 1);
        QVERIFY(QwkTest::showAndWait(&w.window));
        QCOMPARE(guard.log.attached, 2);
        QVERIFY(w.window.windowHandle()->flags() & Qt::FramelessWindowHint);
    }

    void flagsChangedByTheApplicationAreCompletedBeforeShow() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::of(&w.window);
        w.window.setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
        QVERIFY(!(w.window.windowFlags() & Qt::FramelessWindowHint));
        QVERIFY(QwkTest::showAndWait(&w.window));
        QVERIFY(w.window.windowFlags() & Qt::FramelessWindowHint);
        QVERIFY(w.window.windowHandle()->flags() & Qt::FramelessWindowHint);
    }

    void roleIsStoredInTheDynamicProperty() {
        QWidget widget;
        QCOMPARE(WidgetChrome::role(&widget), WindowChrome::NoRole);
        WidgetChrome::setRole(&widget, WindowChrome::Close);
        QCOMPARE(WidgetChrome::role(&widget), WindowChrome::Close);
        QCOMPARE(widget.property("qwkChromeRole").toInt(), int(WindowChrome::Close));
        WidgetChrome::resetRole(&widget);
        QVERIFY(!widget.property("qwkChromeRole").isValid());

        // Qt Designer sets the property as a string or as an integer.
        widget.setProperty("qwkChromeRole", u"Caption"_s);
        QCOMPARE(WidgetChrome::role(&widget), WindowChrome::Caption);
        widget.setProperty("qwkChromeRole", int(WindowChrome::Minimize));
        QCOMPARE(WidgetChrome::role(&widget), WindowChrome::Minimize);
        widget.setProperty("qwkChromeRole", "Close"_ba);
        QCOMPARE(WidgetChrome::role(&widget), WindowChrome::Close);
        widget.setProperty("qwkChromeRole", u"Caption\0suffix"_s);
        QCOMPARE(WidgetChrome::role(&widget), WindowChrome::NoRole);
        widget.setProperty("qwkChromeRole", u"NoSuchRole"_s);
        QCOMPARE(WidgetChrome::role(&widget), WindowChrome::NoRole);
        widget.setProperty("qwkChromeRole", 1000);
        QCOMPARE(WidgetChrome::role(&widget), WindowChrome::NoRole);
        for (const auto &value : {QVariant(true), QVariant(8.9), QVariant((1LL << 32) + 1)}) {
            widget.setProperty("qwkChromeRole", value);
            QCOMPARE(WidgetChrome::role(&widget), WindowChrome::NoRole);
        }
        QCOMPARE(WidgetChrome::role(nullptr), WindowChrome::NoRole);
    }

    void hitTestFollowsTheWidgetTree() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        // The roles are declared before the chrome exists.
        WidgetChrome::setRole(w.titleBar, WindowChrome::Caption);
        WidgetChrome::setRole(w.menu, WindowChrome::Interactive);
        WidgetChrome::setRole(w.close, WindowChrome::Close);
        WidgetChrome::setRole(w.nativeArea, WindowChrome::NativeButtonArea);
        const auto chrome = WidgetChrome::of(&w.window);
        QVERIFY(QwkTest::showAndWait(&w.window));

        QCOMPARE(chrome->roleAt({200, 10}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({60, 10}), WindowChrome::Interactive);
        QCOMPARE(chrome->roleAt({380, 10}), WindowChrome::Close);
        // The native button area takes the role of its ancestor.
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({200, 100}), WindowChrome::Interactive);
        QCOMPARE(chrome->roleAt({-1, 10}), WindowChrome::Interactive);
    }

    void ignoredWidgetsFallBackToTheirAncestors() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::setRole(w.titleBar, WindowChrome::Caption);
        WidgetChrome::setRole(w.close, WindowChrome::Close);
        const auto chrome = WidgetChrome::of(&w.window);
        QVERIFY(QwkTest::showAndWait(&w.window));

        w.close->setEnabled(false);
        QCOMPARE(chrome->roleAt({380, 10}), WindowChrome::Caption);
        w.close->setEnabled(true);

        w.close->hide();
        QCOMPARE(chrome->roleAt({380, 10}), WindowChrome::Caption);
        w.close->show();

        w.close->setAttribute(Qt::WA_TransparentForMouseEvents);
        QCOMPARE(chrome->roleAt({380, 10}), WindowChrome::Caption);
        w.close->setAttribute(Qt::WA_TransparentForMouseEvents, false);

        // A mask removes the part outside it.
        w.close->setMask(QRegion(0, 0, 20, 30));
        QCOMPARE(chrome->roleAt({365, 10}), WindowChrome::Close);
        QCOMPARE(chrome->roleAt({390, 10}), WindowChrome::Caption);
        w.close->clearMask();

        // A disabled caption leaves ordinary content.
        w.titleBar->setEnabled(false);
        QCOMPARE(chrome->roleAt({200, 10}), WindowChrome::Interactive);
        QCOMPARE(chrome->roleAt({380, 10}), WindowChrome::Interactive);
    }

    void overlayWithoutRoleReceivesTheInput() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::setRole(w.titleBar, WindowChrome::Caption);
        const auto chrome = WidgetChrome::of(&w.window);
        auto overlay = new QWidget(&w.window);
        overlay->setGeometry(150, 0, 100, 60);
        QVERIFY(QwkTest::showAndWait(&w.window));
        // Qt delivers the input to the overlay, which is no descendant of the caption.
        QCOMPARE(chrome->roleAt({200, 10}), WindowChrome::Interactive);
        QCOMPARE(chrome->roleAt({100, 10}), WindowChrome::Caption);
    }

    void roleOfTheWindowItselfApplies() {
        FakeBackendGuard guard;
        QWidget window;
        window.resize(100, 100);
        WidgetChrome::setRole(&window, WindowChrome::Caption);
        const auto chrome = WidgetChrome::of(&window);
        QCOMPARE(chrome->roleAt({50, 50}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({150, 50}), WindowChrome::Interactive);
        chrome->setHitTestFunction([](QPoint) { return WindowChrome::Close; });
        QCOMPARE(chrome->roleAt({50, 50}), WindowChrome::Close);
        QCOMPARE(chrome->roleAt({150, 50}), WindowChrome::Interactive);
    }

    void widgetOfAnotherWindowIsIgnored() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::setRole(w.titleBar, WindowChrome::Caption);
        const auto chrome = WidgetChrome::of(&w.window);
        QWidget other;
        w.titleBar->setParent(&other);
        QCOMPARE(chrome->roleAt({200, 10}), WindowChrome::Interactive);
        w.titleBar->setParent(&w.window);
        w.titleBar->show();
        QCOMPARE(chrome->roleAt({200, 10}), WindowChrome::Caption);
    }

    void roleRectFindsTheFirstVisibleWidget() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::setRole(w.nativeArea, WindowChrome::NativeButtonArea);
        WidgetChrome::setRole(w.titleBar, WindowChrome::Caption);
        WidgetChrome::of(&w.window);
        QVERIFY(QwkTest::showAndWait(&w.window));
        const auto backend = guard.log.lastAttached;
        QVERIFY(backend);
        const auto host = backend->host();
        QCOMPARE(host->roleRect(WindowChrome::NativeButtonArea), QRect(0, 0, 40, 30));
        QCOMPARE(host->roleRect(WindowChrome::Caption), QRect(0, 0, 400, 30));
        QVERIFY(host->roleRect(WindowChrome::Close).isEmpty());
        w.nativeArea->hide();
        QVERIFY(host->roleRect(WindowChrome::NativeButtonArea).isEmpty());
    }

    void hiddenAreasAreAllObserved() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::setRole(w.nativeArea, WindowChrome::NativeButtonArea);
        WidgetChrome::setRole(w.close, WindowChrome::NativeButtonArea);
        w.nativeArea->hide();
        w.close->hide();
        WidgetChrome::of(&w.window);
        QVERIFY(QwkTest::showAndWait(&w.window));
        w.close->show();
        QCoreApplication::processEvents();
        const int before = guard.log.roleGeometryChanges;
        w.close->move(100, 0);
        QVERIFY(guard.log.roleGeometryChanges > before);
    }

    void nativeButtonAreaGeometryIsTracked() {
        // The fake backend supports native buttons, therefore the area is tracked.
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::setRole(w.titleBar, WindowChrome::Caption);
        WidgetChrome::of(&w.window);
        QVERIFY(QwkTest::showAndWait(&w.window));

        const int before = guard.log.roleGeometryChanges;
        WidgetChrome::setRole(w.nativeArea, WindowChrome::NativeButtonArea);
        QVERIFY(guard.log.roleGeometryChanges > before);

        const int afterRole = guard.log.roleGeometryChanges;
        w.nativeArea->move(5, 0);
        QVERIFY(guard.log.roleGeometryChanges > afterRole);

        // A widget without the role is not tracked.
        const int afterMove = guard.log.roleGeometryChanges;
        w.menu->move(50, 0);
        QCOMPARE(guard.log.roleGeometryChanges, afterMove);
    }

    void dynamicAreaRegistration() {
        FakeBackendGuard guard;
        TitleBarWindow w;
        WidgetChrome::of(&w.window);
        QVERIFY(QwkTest::showAndWait(&w.window));
        QCoreApplication::processEvents();
        const int before = guard.log.roleGeometryChanges;
        w.nativeArea->setProperty("qwkChromeRole", u"NativeButtonArea"_s);
        QCoreApplication::processEvents();
        QVERIFY(guard.log.roleGeometryChanges > before);
        const int registered = guard.log.roleGeometryChanges;
        w.nativeArea->move(5, 0);
        QVERIFY(guard.log.roleGeometryChanges > registered);
    }

    void destroyingTheWindowDestroysTheChrome() {
        FakeBackendGuard guard;
        auto w = std::make_unique<TitleBarWindow>();
        const QPointer<WidgetChrome> chrome = WidgetChrome::of(&w->window);
        QVERIFY(QwkTest::showAndWait(&w->window));
        w.reset();
        QwkTest::checkHostDestruction(chrome.data(), guard.log);
    }

    void drawnBorderAroundAWindowWithoutSystemBorder() {
        FakeBackendGuard guard;
        QWidget window;
        window.resize(200, 100);
        const auto chrome = WidgetChrome::of(&window);
        chrome->setBorderColor(Qt::red);
        chrome->setInactiveBorderColor(Qt::green);
        chrome->setBorderWidth(3);
        QVERIFY(QwkTest::showAndWait(&window));
        window.activateWindow();
        QTRY_VERIFY(window.isActiveWindow());

        const auto border = window.findChild<QWidget *>(u"qwk-drawn-border"_s);
        QVERIFY(border);
        QVERIFY(border->testAttribute(Qt::WA_TransparentForMouseEvents));
        QTRY_VERIFY(border->isVisible());
        QCOMPARE(border->geometry(), window.rect());

        // A child that is added later and covers the window remains below the border.
        const auto content = new QWidget(&window);
        content->setGeometry(window.rect());
        content->setAutoFillBackground(true);
        QPalette palette = content->palette();
        palette.setColor(QPalette::Window, Qt::white);
        content->setPalette(palette);
        content->show();
        WidgetChrome::setRole(content, WindowChrome::Caption);
        QTRY_COMPARE(window.grab().toImage().pixelColor(1, 1), QColor(Qt::red));
        QCOMPARE(window.grab().toImage().pixelColor(100, 50), QColor(Qt::white));
        QCOMPARE(window.grab().toImage().pixelColor(3, 50), QColor(Qt::white));
        // The hit test ignores the border.
        QCOMPARE(chrome->roleAt({1, 1}), WindowChrome::Caption);

        // The arc crosses the diagonal between the two straight edges.
        guard.config.drawnBorderRadius = 8;
        chrome->setWindowCornerPreference(WindowChrome::RoundedCorners);
        QTRY_COMPARE(window.grab().toImage().pixelColor(1, 1), QColor(Qt::white));
        QCOMPARE(window.grab().toImage().pixelColor(3, 3), QColor(Qt::red));
        guard.config.drawnBorderRadius = 0;
        chrome->setWindowCornerPreference(WindowChrome::SquareCorners);
        QTRY_COMPARE(window.grab().toImage().pixelColor(1, 1), QColor(Qt::red));

        QWidget other;
        other.show();
        other.activateWindow();
        QTRY_VERIFY(!window.isActiveWindow());
        QTRY_COMPARE(window.grab().toImage().pixelColor(1, 1), QColor(Qt::green));

        window.resize(240, 120);
        QTRY_COMPARE(border->geometry(), window.rect());
        window.showMaximized();
        QTRY_VERIFY(!border->isVisible());
        window.showNormal();
        QTRY_VERIFY(border->isVisible());

        chrome->setEnabled(false);
        QVERIFY(!window.findChild<QWidget *>(u"qwk-drawn-border"_s));
    }

    void noDrawnBorderWithASystemBorder() {
        FakeBackendGuard guard;
        guard.config.nextHasSystemBorder = true;
        QWidget window;
        const auto chrome = WidgetChrome::of(&window);
        chrome->setBorderColor(Qt::red);
        window.resize(200, 100);
        QVERIFY(QwkTest::showAndWait(&window));
        QVERIFY(!window.findChild<QWidget *>(u"qwk-drawn-border"_s));
    }

private:
    Q_DISABLE_COPY_MOVE(WidgetChromeTest)
};

WidgetChromeTest::~WidgetChromeTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QApplication, WidgetChromeTest>(argc, argv);
}

#include "tst_widgetchrome.moc"
