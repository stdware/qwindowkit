/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QWindow>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>

#include <QWKWidgets/widgetchrome.h>

#include <memory>

#include <objc/runtime.h>

#include "cocoawindow.h"

#include "../shared/windowexposure.h"

using QwkTest::viewOf;

/*
 * The process-wide method replacement of the Cocoa backend, which exists while at least one
 * window is attached, as specified in tests/manual/cocoa-hooks.md. Only mouseDownCanMoveWindow
 * of the view class of Qt is replaced, because Qt keeps the style mask and the transparent title
 * bar of the window flags itself.
 */
class tst_CocoaHooks final : public QObject {
    Q_OBJECT
public:
    tst_CocoaHooks() = default;
    ~tst_CocoaHooks() override;

private Q_SLOTS:
    void initTestCase();

    void replacesOneMethodWhileAWindowIsAttached();
    void restoresTheMethodsAfterTheLastProxy_data();
    void restoresTheMethodsAfterTheLastProxy();
    void managedViewsDoNotMoveTheWindow();
    void translucentManagedViewsDoNotMoveTheWindow();
    void keepsTheSettingsAfterAHandleRecreation();

private:
    /**
     * @brief Implementations of the checked methods: the NSWindow methods, which the backend
     *        leaves unchanged, and mouseDownCanMoveWindow of the view class, which the backend
     *        replaces while a managed window exists.
     */
    struct Implementations final {
        IMP setStyleMask;
        IMP setTitlebarAppearsTransparent;
        IMP mouseDownCanMoveWindow;
        IMP sendEvent;

        bool operator==(const Implementations &other) const {
            return setStyleMask == other.setStyleMask &&
                   setTitlebarAppearsTransparent == other.setTitlebarAppearsTransparent &&
                   mouseDownCanMoveWindow == other.mouseDownCanMoveWindow &&
                   sendEvent == other.sendEvent;
        }
    };

    [[nodiscard]] Implementations current() const;
    static std::unique_ptr<QWidget> createWindow(bool managed);
    Class viewClass = Nil;
    Implementations original = {};

    Q_DISABLE_COPY_MOVE(tst_CocoaHooks)
};

tst_CocoaHooks::~tst_CocoaHooks() = default;

std::unique_ptr<QWidget> tst_CocoaHooks::createWindow(bool managed) {
    auto window = std::make_unique<QWidget>();
    window->resize(240, 160);
    if (managed) {
        QWK::WidgetChrome::of(window.get());
    }
    if (!QwkTest::showAndWait(window.get()))
        return nullptr;
    return window;
}

tst_CocoaHooks::Implementations tst_CocoaHooks::current() const {
    Class windowClass = [NSWindow class];
    return {
        class_getMethodImplementation(windowClass, @selector(setStyleMask:)),
            class_getMethodImplementation(windowClass, @selector(setTitlebarAppearsTransparent:)),
            class_getMethodImplementation(viewClass, @selector(mouseDownCanMoveWindow)),
            class_getMethodImplementation(windowClass, @selector(sendEvent:)),
    };
}

void tst_CocoaHooks::initTestCase() {
    auto plain = createWindow(false);
    QVERIFY(plain);
    viewClass = [viewOf(plain.get()) class];
    original = current();
}

void tst_CocoaHooks::replacesOneMethodWhileAWindowIsAttached() {
    auto first = createWindow(true);
    QVERIFY(first);
    const Implementations installed = current();
    QVERIFY(installed.setStyleMask == original.setStyleMask);
    QVERIFY(installed.setTitlebarAppearsTransparent == original.setTitlebarAppearsTransparent);
    QVERIFY(installed.mouseDownCanMoveWindow != original.mouseDownCanMoveWindow);
    QVERIFY(installed.sendEvent == original.sendEvent);

    // Another window does not install the replacement again.
    auto second = createWindow(true);
    QVERIFY(second);
    QVERIFY(current() == installed);
}

void tst_CocoaHooks::restoresTheMethodsAfterTheLastProxy_data() {
    QTest::addColumn<bool>("reverse");
    QTest::newRow("creation order") << false;
    QTest::newRow("reverse order") << true;
}

void tst_CocoaHooks::restoresTheMethodsAfterTheLastProxy() {
    QFETCH(bool, reverse);
    for (int round = 0; round < 2; ++round) {
        auto first = createWindow(true);
        auto second = createWindow(true);
        QVERIFY(first && second);
        const Implementations installed = current();
        QVERIFY(!(installed == original));

        (reverse ? second : first).reset();
        QVERIFY(current() == installed);
        auto &remaining = reverse ? first : second;
        QVERIFY(![viewOf(remaining.get()) mouseDownCanMoveWindow]);

        remaining.reset();
        QCoreApplication::processEvents();
        QVERIFY(current() == original);
    }
}

void tst_CocoaHooks::managedViewsDoNotMoveTheWindow() {
    auto plain = createWindow(false);
    QVERIFY(plain);
    const BOOL plainValue = [viewOf(plain.get()) mouseDownCanMoveWindow];

    auto managed = createWindow(true);
    QVERIFY(managed);
    QVERIFY(![viewOf(managed.get()) mouseDownCanMoveWindow]);
    // An unmanaged window keeps the result of the original implementation.
    QCOMPARE([viewOf(plain.get()) mouseDownCanMoveWindow], plainValue);
}

/*
 * The view of Qt is not opaque in a translucent window, which the effects require, and its
 * original implementation then lets a press on the caption move the window.
 */
void tst_CocoaHooks::translucentManagedViewsDoNotMoveTheWindow() {
    auto plain = std::make_unique<QWidget>();
    plain->setAttribute(Qt::WA_TranslucentBackground);
    plain->resize(240, 160);
    QVERIFY(QwkTest::showAndWait(plain.get()));
    QVERIFY([viewOf(plain.get()) mouseDownCanMoveWindow]);

    auto managed = std::make_unique<QWidget>();
    managed->setAttribute(Qt::WA_TranslucentBackground);
    managed->resize(240, 160);
    QWK::WidgetChrome::of(managed.get());
    QVERIFY(QwkTest::showAndWait(managed.get()));
    QVERIFY(![viewOf(managed.get()) mouseDownCanMoveWindow]);
    QVERIFY([viewOf(plain.get()) mouseDownCanMoveWindow]);
}

void tst_CocoaHooks::keepsTheSettingsAfterAHandleRecreation() {
    auto window = createWindow(true);
    QVERIFY(window);

    /*
     * The window id is the address of the NSView, which the new view can reuse, therefore the
     * recreation is observed through the platform window instead of the window id.
     */
    window->windowHandle()->destroy();
    QVERIFY(!window->windowHandle()->handle());
    QVERIFY(QwkTest::showAndWait(window.get()));
    QVERIFY(window->windowHandle()->handle());

    NSWindow *nswindow = QwkTest::nsWindow(window.get());
    QTRY_VERIFY(nswindow.styleMask & NSWindowStyleMaskFullSizeContentView);
    QVERIFY(nswindow.titlebarAppearsTransparent);
    QVERIFY(![viewOf(window.get()) mouseDownCanMoveWindow]);
    QVERIFY(!(current() == original));

    window.reset();
    QCoreApplication::processEvents();
    QVERIFY(current() == original);
}

QTEST_MAIN(tst_CocoaHooks)

#include "tst_cocoahooks.moc"
