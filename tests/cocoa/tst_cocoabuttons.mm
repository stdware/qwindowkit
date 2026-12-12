/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QWidget>

#include <QWKWidgets/widgetchrome.h>
#ifdef TEST_QUICK
#  include <QtQuick/QQuickItem>
#  include <QtQuick/QQuickWindow>
#  include <QWKQuick/quickchrome.h>
#endif

#include <cmath>
#include <memory>

#include "cocoawindow.h"

#include "../shared/windowexposure.h"

using QWK::WidgetChrome;
using QWK::WindowChrome;

/*
 * The native window buttons of an NSWindow with a window chrome on the Cocoa platform: their
 * visibility, which AppKit can change again, and their position in the item with the role
 * NativeButtonArea.
 */
class tst_CocoaButtons final : public QObject {
    Q_OBJECT
public:
    tst_CocoaButtons() = default;
    ~tst_CocoaButtons() override;

private Q_SLOTS:
    void init();
    void cleanup();

    void showsTheButtonsByDefault();
    void hidesTheButtonsOnRequest();
    void revertsButtonsShownByAppKit();
    void centersTheButtonsInTheArea();
    void followsTheAreaWidget();
    void followsTheAreaInALayout();
    void keepsTheButtonsWhenTheAreaIsDestroyed();
#ifdef TEST_QUICK
    void followsTheAreaItem();
#endif

private:
    /** @brief Returns the native window button of a kind of the NSWindow of a window. */
    static NSButton *button(QWindow *window, NSWindowButton kind) {
        return [QwkTest::nsWindow(window) standardWindowButton:kind];
    }
    /**
     * @brief Returns the center of the minimize button in the coordinates of the Qt view, with the
     *        y axis downwards.
     */
    static QPointF middleButtonCenter(QWindow *window) {
        NSButton *mid = button(window, NSWindowMiniaturizeButton);
        const CGFloat titleBarHeight = mid.superview.frame.size.height;
        const NSRect frame = mid.frame;
        return {frame.origin.x + frame.size.width / 2,
                titleBarHeight - (frame.origin.y + frame.size.height / 2)};
    }
    /**
     * @brief Returns whether the minimize button is centered at a point of the Qt view within 1
     *        pixel.
     */
    static bool centeredAt(QWindow *window, QPointF center) {
        const auto actual = middleButtonCenter(window);
        return std::abs(actual.x() - center.x()) <= 1 && std::abs(actual.y() - center.y()) <= 1;
    }
    /** @brief Returns whether every native window button has the hidden state @a hidden. */
    [[nodiscard]] bool buttonsHidden(bool hidden) const {
        for (auto kind : {NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton}) {
            NSButton *current = button(window->windowHandle(), kind);
            if (!current || bool(current.hidden) != hidden)
                return false;
        }
        return true;
    }

    std::unique_ptr<QWidget> window;
    WidgetChrome *chrome = nullptr;

    Q_DISABLE_COPY_MOVE(tst_CocoaButtons)
};

tst_CocoaButtons::~tst_CocoaButtons() = default;

void tst_CocoaButtons::init() {
    window = std::make_unique<QWidget>();
    window->resize(480, 320);
    chrome = WidgetChrome::of(window.get());
    QVERIFY(QwkTest::showAndWait(window.get()));
}

void tst_CocoaButtons::cleanup() {
    window.reset();
    chrome = nullptr;
}

void tst_CocoaButtons::showsTheButtonsByDefault() {
    QVERIFY(WindowChrome::isFeatureSupported(WindowChrome::NativeButtons));
    QTRY_VERIFY(buttonsHidden(false));
}

void tst_CocoaButtons::hidesTheButtonsOnRequest() {
    chrome->setNativeButtonsVisible(false);
    QTRY_VERIFY(buttonsHidden(true));
    chrome->resetNativeButtonsVisible();
    QTRY_VERIFY(buttonsHidden(false));
    chrome->setNativeButtonsVisible(false);
    QTRY_VERIFY(buttonsHidden(true));
    // Disabling the chrome shows the buttons of the system again.
    chrome->setEnabled(false);
    QTRY_VERIFY(buttonsHidden(false));
}

void tst_CocoaButtons::revertsButtonsShownByAppKit() {
    chrome->setNativeButtonsVisible(false);
    QTRY_VERIFY(buttonsHidden(true));
    button(window->windowHandle(), NSWindowCloseButton).hidden = NO;
    QTRY_VERIFY(buttonsHidden(true));
}

void tst_CocoaButtons::centersTheButtonsInTheArea() {
    auto area = new QWidget(window.get());
    area->setGeometry(200, 4, 120, 20);
    area->show();
    WidgetChrome::setRole(area, WindowChrome::NativeButtonArea);
    QTRY_VERIFY(centeredAt(window->windowHandle(), QRectF(200, 4, 120, 20).center()));

    // The other buttons keep the native spacing on both sides of the middle button.
    const CGFloat left = button(window->windowHandle(), NSWindowCloseButton).frame.origin.x;
    const CGFloat mid = button(window->windowHandle(), NSWindowMiniaturizeButton).frame.origin.x;
    const CGFloat right = button(window->windowHandle(), NSWindowZoomButton).frame.origin.x;
    QVERIFY(mid - left > 0);
    QCOMPARE(right - mid, mid - left);
}

void tst_CocoaButtons::followsTheAreaWidget() {
    auto area = new QWidget(window.get());
    area->setGeometry(40, 0, 80, 28);
    WidgetChrome::setRole(area, WindowChrome::NativeButtonArea);
    area->show();
    QTRY_VERIFY(centeredAt(window->windowHandle(), {80, 14}));
    area->move(240, 0);
    QTRY_VERIFY(centeredAt(window->windowHandle(), {280, 14}));
}

void tst_CocoaButtons::followsTheAreaInALayout() {
    auto layout = new QHBoxLayout(window.get());
    layout->setContentsMargins({});
    layout->addStretch();
    auto area = new QWidget(window.get());
    area->setFixedSize(100, 28);
    layout->addWidget(area, 0, Qt::AlignTop);
    WidgetChrome::setRole(area, WindowChrome::NativeButtonArea);
    QTRY_VERIFY(centeredAt(window->windowHandle(), {window->width() - 50.0, 14}));
    window->resize(640, 360);
    QTRY_VERIFY(centeredAt(window->windowHandle(), {640 - 50.0, 14}));
}

void tst_CocoaButtons::keepsTheButtonsWhenTheAreaIsDestroyed() {
    const auto nativeCenter = middleButtonCenter(window->windowHandle());
    auto area = new QWidget(window.get());
    area->setGeometry(240, 0, 80, 28);
    WidgetChrome::setRole(area, WindowChrome::NativeButtonArea);
    area->show();
    QTRY_VERIFY(centeredAt(window->windowHandle(), {280, 14}));
    auto alternate = new QWidget(window.get());
    alternate->setGeometry(40, 0, 80, 28);
    WidgetChrome::setRole(alternate, WindowChrome::NativeButtonArea);
    alternate->show();
    area->hide();
    QTRY_VERIFY(centeredAt(window->windowHandle(), {80, 14}));
    area->show();
    QTRY_VERIFY(centeredAt(window->windowHandle(), {280, 14}));
    delete area;
    QTRY_VERIFY(centeredAt(window->windowHandle(), {80, 14}));
    delete alternate;
    QTRY_VERIFY(centeredAt(window->windowHandle(), nativeCenter));
    window->resize(500, 320);
    QTest::qWait(200);
    QTRY_VERIFY(buttonsHidden(false));
}

#ifdef TEST_QUICK
void tst_CocoaButtons::followsTheAreaItem() {
    QQuickWindow quickWindow;
    quickWindow.resize(480, 320);
    QQuickItem bar(quickWindow.contentItem());
    bar.setSize({480, 28});
    QQuickItem area(&bar);
    area.setPosition({40, 0});
    area.setSize({80, 28});
    QWK::QuickChrome::setRole(&area, WindowChrome::NativeButtonArea);
    QVERIFY(QWK::QuickChrome::find(&quickWindow));
    QVERIFY(QwkTest::showAndWait(&quickWindow));
    QTRY_VERIFY(centeredAt(&quickWindow, {80, 14}));
    // A move of an ancestor moves the area in the scene.
    bar.setX(200);
    QTRY_VERIFY(centeredAt(&quickWindow, {280, 14}));
}
#endif

QTEST_MAIN(tst_CocoaButtons)

#include "tst_cocoabuttons.moc"
