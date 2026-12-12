/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QRegularExpression>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>

#include <QWKWidgets/widgetchrome.h>

#include <memory>

#include "cocoawindow.h"

#include "../shared/destroyablewidget.h"

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using QWK::WidgetChrome;
using QWK::WindowChrome;

using QwkTest::DestroyableWidget;

/*
 * The effects on the Cocoa platform: the effect views below the content view of Qt, the clear
 * background of the window while an effect is active, the requested and the active effect, and
 * the removal of the views when the chrome is disabled. The opacity of the window is not checked,
 * because the window class of Qt reports the opacity of the surface format.
 */
class tst_CocoaEffects final : public QObject {
    Q_OBJECT
public:
    tst_CocoaEffects() = default;
    ~tst_CocoaEffects() override;

private Q_SLOTS:
    void init();
    void cleanup();

    void reportsTheSupportedEffects();
    void blurShowsTheVisualEffectView();
    void noEffectRestoresTheWindow();
    void unsupportedEffectIsKeptButInactive();
    void liquidGlassStylesAndSettings();
    void switchingEffectsHidesThePreviousView();
    void disablingRemovesTheViews();
    void recreationAppliesTheEffectAgain();

private:
    [[nodiscard]] NSView *contentView() const {
        return QwkTest::viewOf(window.get());
    }
    [[nodiscard]] NSView *effectView(NSString *identifier) const {
        for (NSView *view in [[contentView() superview] subviews]) {
            if ([view.identifier isEqualToString:identifier])
                return view;
        }
        return nil;
    }
    /** @brief Returns whether the running system provides NSGlassEffectView. */
    static bool glassAvailable() {
        if (@available(macOS 26.0, *))
            return NSClassFromString(@"NSGlassEffectView") != nil;
        return false;
    }

    std::unique_ptr<DestroyableWidget> window;
    WidgetChrome *chrome = nullptr;
    NSColor *originalBackground = nil;
    bool originalLayerOpaque = false;
    CGColorRef originalLayerBackground = nullptr;

    Q_DISABLE_COPY_MOVE(tst_CocoaEffects)
};

tst_CocoaEffects::~tst_CocoaEffects() = default;

static NSString *const kBlurView = @"QWindowKitBlurEffectView";
static NSString *const kGlassView = @"QWindowKitGlassEffectView";

void tst_CocoaEffects::init() {
    window = std::make_unique<DestroyableWidget>();
    window->resize(320, 240);
    chrome = WidgetChrome::of(window.get());
    QVERIFY(QwkTest::showAndWait(window.get()));
    originalBackground = QwkTest::nsWindow(window.get()).backgroundColor;
    originalLayerOpaque = contentView().layer.opaque;
    originalLayerBackground = contentView().layer.backgroundColor;
}

void tst_CocoaEffects::cleanup() {
    window.reset();
    chrome = nullptr;
}

void tst_CocoaEffects::reportsTheSupportedEffects() {
    QVERIFY(WindowChrome::isEffectSupported(WindowChrome::NoEffect));
    QVERIFY(WindowChrome::isEffectSupported(WindowChrome::Blur));
    QVERIFY(!WindowChrome::isEffectSupported(WindowChrome::Mica));
    QVERIFY(!WindowChrome::isEffectSupported(WindowChrome::MicaAlt));
    QVERIFY(!WindowChrome::isEffectSupported(WindowChrome::Acrylic));
    QCOMPARE(WindowChrome::isEffectSupported(WindowChrome::LiquidGlass), glassAvailable());
    QCOMPARE(WindowChrome::isEffectSupported(WindowChrome::LiquidGlassClear), glassAvailable());
}

void tst_CocoaEffects::blurShowsTheVisualEffectView() {
    QSignalSpy spy(chrome, &WindowChrome::activeEffectChanged);
    chrome->setEffect(WindowChrome::Blur);
    QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
    QCOMPARE(spy.size(), 1);
    NSView *view = effectView(kBlurView);
    QVERIFY(view);
    QVERIFY([view isKindOfClass:[NSVisualEffectView class]]);
    QVERIFY(!view.hidden);
    // The view inherits the appearance of the window.
    QVERIFY(view.appearance == nil);
    QVERIFY([QwkTest::nsWindow(window.get()).backgroundColor isEqual:NSColor.clearColor]);
}

void tst_CocoaEffects::noEffectRestoresTheWindow() {
    chrome->setEffect(WindowChrome::Blur);
    QVERIFY([QwkTest::nsWindow(window.get()).backgroundColor isEqual:NSColor.clearColor]);
    chrome->resetEffect();
    QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
    QVERIFY(!effectView(kBlurView) || effectView(kBlurView).hidden);
    QVERIFY([QwkTest::nsWindow(window.get()).backgroundColor isEqual:originalBackground]);
    // The layer of the content view of Qt returns to its original opacity and background.
    QCOMPARE(bool(contentView().layer.opaque), originalLayerOpaque);
    const CGColorRef layerBackground = contentView().layer.backgroundColor;
    QVERIFY(layerBackground == originalLayerBackground ||
            (layerBackground && originalLayerBackground &&
             CGColorEqualToColor(layerBackground, originalLayerBackground)));
}

void tst_CocoaEffects::unsupportedEffectIsKeptButInactive() {
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"does not support|not available"_s));
    chrome->setEffect(WindowChrome::Mica);
    QCOMPARE(chrome->effect(), WindowChrome::Mica);
    QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
    QVERIFY(!effectView(kBlurView) || effectView(kBlurView).hidden);
}

void tst_CocoaEffects::liquidGlassStylesAndSettings() {
    if (!glassAvailable()) {
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"not available"_s));
        chrome->setEffect(WindowChrome::LiquidGlass);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        return;
    }
    chrome->setEffectTint(QColor(255, 0, 0, 128));
    chrome->setEffectCornerRadius(12);
    chrome->setEffect(WindowChrome::LiquidGlass);
    QCOMPARE(chrome->activeEffect(), WindowChrome::LiquidGlass);
    NSView *view = effectView(kGlassView);
    QVERIFY(view);
    QVERIFY(!view.hidden);
    QCOMPARE([[view valueForKey:@"style"] intValue], 0);
    QCOMPARE([[view valueForKey:@"cornerRadius"] doubleValue], 12.0);
    NSColor *tint =
        [[view valueForKey:@"tintColor"] colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
    QVERIFY(tint);
    QCOMPARE(qRound(tint.redComponent * 255), 255);
    QCOMPARE(qRound(tint.alphaComponent * 255), 128);
    // A custom radius rounds the container of the effect views.
    QCOMPARE(view.superview.layer.cornerRadius, 12.0);

    chrome->setEffect(WindowChrome::LiquidGlassClear);
    QCOMPARE([[view valueForKey:@"style"] intValue], 1);

    chrome->resetEffectTint();
    QVERIFY([view valueForKey:@"tintColor"] == nil);
    chrome->resetEffectCornerRadius();
    QCOMPARE(view.superview.layer.cornerRadius, 0.0);
}

void tst_CocoaEffects::switchingEffectsHidesThePreviousView() {
    chrome->setEffect(WindowChrome::Blur);
    QVERIFY(effectView(kBlurView) && !effectView(kBlurView).hidden);
    if (glassAvailable()) {
        chrome->setEffect(WindowChrome::LiquidGlass);
        QVERIFY(effectView(kBlurView).hidden);
        QVERIFY(effectView(kGlassView) && !effectView(kGlassView).hidden);
        chrome->setEffect(WindowChrome::Blur);
        QVERIFY(effectView(kGlassView).hidden);
    }
    QVERIFY(effectView(kBlurView) && !effectView(kBlurView).hidden);
    QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
}

void tst_CocoaEffects::disablingRemovesTheViews() {
    chrome->setEffect(WindowChrome::Blur);
    QVERIFY(effectView(kBlurView));
    chrome->setEnabled(false);
    QVERIFY(!effectView(kBlurView));
    QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
    QCOMPARE(chrome->effect(), WindowChrome::Blur);
    QVERIFY([QwkTest::nsWindow(window.get()).backgroundColor isEqual:originalBackground]);
    chrome->resetEnabled();
    QVERIFY(effectView(kBlurView));
    QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
}

void tst_CocoaEffects::recreationAppliesTheEffectAgain() {
    chrome->setEffect(WindowChrome::Blur);
    window->hide();
    window->destroy();
    QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
    QVERIFY(QwkTest::showAndWait(window.get()));
    QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
    QVERIFY(effectView(kBlurView));
    QVERIFY(effectView(kBlurView) && !effectView(kBlurView).hidden);
}

QTEST_MAIN(tst_CocoaEffects)

#include "tst_cocoaeffects.moc"
