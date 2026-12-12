/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

#include <QWKWidgets/widgetchrome.h>
#ifdef TEST_QUICK
#  include <QtQml/QQmlComponent>
#  include <QtQml/QQmlEngine>
#  include <QtQuick/QQuickWindow>
#  include <QWKQuick/quickchrome.h>
#  include <QWKQuick/qwkquickglobal.h>
#endif

#include <memory>

#include "cocoawindow.h"

#include "../shared/destroyablewidget.h"

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using QWK::WidgetChrome;
using QWK::WindowChrome;

using QwkTest::DestroyableWidget;
using QwkTest::nsWindow;

/*
 * The state of an NSWindow with a window chrome on the Cocoa platform: the content extends over
 * the title bar through the window flags of Qt, the title text is hidden, the state is restored
 * when the chrome is disabled or destroyed, and the safe area does not move the layout of a
 * widget window.
 */
class tst_CocoaChrome final : public QObject {
    Q_OBJECT
public:
    tst_CocoaChrome() = default;
    ~tst_CocoaChrome() override;

private Q_SLOTS:
    void cleanup();

    void extendsTheContentOverTheTitleBar();
    void keepsTheStateAtFlagChangesOfQt();
    void restoresTheTitleBarWhenDisabled();
    void restoresTheTitleBarWhenDestroyed();
    void chromeOfAVisibleWindow();
    void layoutIgnoresTheSafeArea();
    void reattachesAfterRecreation();
    void drawsNoBorderAroundTheNativeFrame();
#ifdef TEST_QUICK
    void quickFlagsAssignedAfterTheChrome();
#endif

private:
    /**
     * @brief Returns whether an NSWindow has the state of the window chrome: a full-size content
     *        view, a transparent title bar and a hidden title.
     */
    static bool hasChromeState(NSWindow *w) {
        return (w.styleMask & NSWindowStyleMaskFullSizeContentView) &&
               w.titlebarAppearsTransparent && w.titleVisibility == NSWindowTitleHidden;
    }
    /** @brief Returns whether an NSWindow has the system title bar with a visible title. */
    static bool hasSystemState(NSWindow *w) {
        return w && !(w.styleMask & NSWindowStyleMaskFullSizeContentView) &&
               !w.titlebarAppearsTransparent && w.titleVisibility == NSWindowTitleVisible;
    }
    WidgetChrome *createDecoratedWidget();
    bool showWidget();

    std::unique_ptr<DestroyableWidget> widget;

    Q_DISABLE_COPY_MOVE(tst_CocoaChrome)
};

tst_CocoaChrome::~tst_CocoaChrome() = default;

void tst_CocoaChrome::cleanup() {
    widget.reset();
}

WidgetChrome *tst_CocoaChrome::createDecoratedWidget() {
    widget = std::make_unique<DestroyableWidget>();
    return WidgetChrome::of(widget.get());
}

bool tst_CocoaChrome::showWidget() {
    widget->resize(400, 300);
    return QwkTest::showAndWait(widget.get());
}

void tst_CocoaChrome::extendsTheContentOverTheTitleBar() {
    const auto chrome = createDecoratedWidget();
    QVERIFY(widget->windowFlags() & Qt::ExpandedClientAreaHint);
    QVERIFY(widget->windowFlags() & Qt::NoTitleBarBackgroundHint);
    QVERIFY(showWidget());
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
    // The content view covers the whole frame of the window.
    NSView *view = QwkTest::viewOf(widget.get());
    QCOMPARE(view.frame.size.height, nsWindow(widget->windowHandle()).frame.size.height);
    QVERIFY(chrome->isEnabled());
}

void tst_CocoaChrome::keepsTheStateAtFlagChangesOfQt() {
    createDecoratedWidget();
    QVERIFY(showWidget());
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
    // Qt writes the style mask again for every change of the window flags.
    const auto window = widget->windowHandle();
    window->setFlags(window->flags() | Qt::WindowStaysOnTopHint);
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
    window->setFlags(window->flags() & ~Qt::WindowStaysOnTopHint);
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
}

void tst_CocoaChrome::restoresTheTitleBarWhenDisabled() {
    const auto chrome = createDecoratedWidget();
    QVERIFY(showWidget());
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));

    chrome->setEnabled(false);
    QTRY_VERIFY(hasSystemState(nsWindow(widget->windowHandle())));
    QVERIFY(!(widget->windowFlags() & Qt::ExpandedClientAreaHint));
    QVERIFY(widget->isVisible());

    chrome->resetEnabled();
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
}

void tst_CocoaChrome::drawsNoBorderAroundTheNativeFrame() {
    // AppKit draws the frame of the window, whose color the backend cannot change.
    QVERIFY(!WindowChrome::isFeatureSupported(WindowChrome::BorderColor));
    const auto chrome = createDecoratedWidget();
    chrome->setBorderColor(Qt::red);
    QVERIFY(showWidget());
    QVERIFY(!widget->findChild<QWidget *>(u"qwk-drawn-border"_s));
}

void tst_CocoaChrome::restoresTheTitleBarWhenDestroyed() {
    const auto chrome = createDecoratedWidget();
    QVERIFY(showWidget());
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
    delete chrome;
    QTRY_VERIFY(hasSystemState(nsWindow(widget->windowHandle())));
    QVERIFY(widget->isVisible());
}

void tst_CocoaChrome::chromeOfAVisibleWindow() {
    widget = std::make_unique<DestroyableWidget>();
    QVERIFY(showWidget());
    QVERIFY(hasSystemState(nsWindow(widget->windowHandle())));
    const auto view = widget->winId();
    WidgetChrome::of(widget.get());
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
    // The window remains visible, and its native window is not recreated.
    QVERIFY(widget->isVisible());
    QCOMPARE(widget->winId(), view);
}

void tst_CocoaChrome::layoutIgnoresTheSafeArea() {
    widget = std::make_unique<DestroyableWidget>();
    auto layout = new QVBoxLayout(widget.get());
    layout->setContentsMargins({});
    auto titleBar = new QWidget(widget.get());
    titleBar->setFixedHeight(30);
    layout->addWidget(titleBar);
    layout->addStretch();
    const auto chrome = WidgetChrome::of(widget.get());
    QVERIFY(showWidget());
    QTRY_VERIFY(widget->windowHandle()->safeAreaMargins().top() > 0);
    QTRY_COMPARE(titleBar->y(), 0);
    QCOMPARE(widget->contentsMargins(), QMargins());

    // Without the chrome, the safe-area margins of Qt apply again.
    chrome->setEnabled(false);
    QVERIFY(widget->testAttribute(Qt::WA_ContentsMarginsRespectsSafeArea));
}

void tst_CocoaChrome::reattachesAfterRecreation() {
    createDecoratedWidget();
    QVERIFY(showWidget());
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
    widget->hide();
    widget->destroy();
    QVERIFY(showWidget());
    QTRY_VERIFY(hasChromeState(nsWindow(widget->windowHandle())));
}

#ifdef TEST_QUICK
/*
 * The attached object is created before the later property assignments of the same object, and
 * the flags of the document replace the flags that the chrome has added. The flags are added
 * again before the window is shown.
 */
void tst_CocoaChrome::quickFlagsAssignedAfterTheChrome() {
    QWK::registerQmlTypes();
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport QWindowKit\n"
                      "Window { width: 300; height: 200; WindowChrome.enabled: true;"
                      "         flags: Qt.Window | Qt.WindowTitleHint | Qt.WindowCloseButtonHint;"
                      "         visible: true }",
                      QUrl());
    std::unique_ptr<QObject> root(component.create());
    const auto window = qobject_cast<QQuickWindow *>(root.get());
    QVERIFY2(window, qUtf8Printable(component.errorString()));
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QVERIFY(window->flags() & Qt::ExpandedClientAreaHint);
    QTRY_VERIFY(hasChromeState(nsWindow(window)));
}
#endif

QTEST_MAIN(tst_CocoaChrome)

#include "tst_cocoachrome.moc"
