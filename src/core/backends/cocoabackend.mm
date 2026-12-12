/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cocoabackend_p.h"

#include <objc/runtime.h>
#include <AppKit/AppKit.h>

#include <Cocoa/Cocoa.h>

#include <QtCore/QHash>
#include <QtCore/QScopeGuard>
#include <QtGui/QColor>
#include <QtGui/QGuiApplication>

#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <optional>
#include <utility>

#include "backendregistry_p.h"
#include "qwkglobal_p.h"
#include "windowchrome_p.h"

using namespace Qt::StringLiterals;

/*
 * https://forgetsou.github.io/2020/11/06/macos%E5%BC%80%E5%8F%91-%E5%85%B3%E9%97%AD-%E6%9C%80%E5%B0%8F%E5%8C%96-%E5%85%A8%E5%B1%8F%E5%B1%85%E4%B8%AD%E5%A4%84%E7%90%86(%E4%BB%BFMac%20QQ)/
 * https://nyrra33.com/2019/03/26/changing-titlebars-height/
 */

namespace QWK {

    struct NSWindowProxy;
    class CocoaSystemButtons;

    /**
     * @brief Proxies of the attached windows, keyed by the content view of Qt.
     *
     * The process-wide hooks and the window observer find the proxy of a view or a window here.
     */
    using ProxyList = QHash<WId, NSWindowProxy *>;
    Q_GLOBAL_STATIC_WITH_ARGS(ProxyList, g_proxyList, ())
}

// Objective C++ Begin

/**
 * @brief Observer of the full screen and resize notifications of all windows, which forwards them
 *        to the proxy of an attached window.
 */
@interface QWK_NSWindowObserver : NSObject {
}
@end

/**
 * @brief Observer of the @c window property of the content view, which reports the @c NSWindow as
 *        soon as it becomes available.
 */
@interface QWK_NSViewObserver : NSObject
- (instancetype)initWithProxy:(QWK::NSWindowProxy *)proxy;
@end

/**
 * @brief Observer of the changes that AppKit makes to the visibility and the position of the
 *        native window buttons.
 */
@interface QWK_NSButtonObserver : NSObject
- (instancetype)initWithButtons:(QWK::CocoaSystemButtons *)owner;

- (void)attach:(NSArray<NSButton *> *)buttons;
- (void)detach;
- (void)setObservesFrames:(BOOL)enabled;
@end

// Objective C++ End

namespace QWK {

    /** @brief Liquid Glass view configuration and reversible container layer changes. */
    class CocoaGlassEffect final {
    public:
        CocoaGlassEffect() = default;
        ~CocoaGlassEffect();

        bool show(NSView *glassView, bool created, WindowChrome::Effect effect, const QColor &tint,
                  qreal radius) {
            if (!glassView)
                return false;
            if (created) {
                NSView *contentView = [[NSView alloc] initWithFrame:glassView.bounds];
                contentView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
                [glassView setValue:contentView forKey:@"contentView"];
                [contentView release];
            }
            glassView.frame = [glassView.superview bounds];
            glassView.hidden = NO;
            setContainerRadius(glassView.superview, radius);
            [glassView setValue:@(effect == WindowChrome::LiquidGlassClear ? 1 : 0)
                         forKey:@"style"];
            [glassView setValue:@(radius) forKey:@"cornerRadius"];
            [glassView setValue:tintColor(tint) forKey:@"tintColor"];
            return true;
        }

        void restore(NSView *container) {
            setContainerRadius(container, 0);
        }

    private:
        [[nodiscard]] static NSColor *tintColor(const QColor &glassTintColor) {
            if (!glassTintColor.isValid())
                return nil;
            return [NSColor colorWithSRGBRed:glassTintColor.redF()
                                       green:glassTintColor.greenF()
                                        blue:glassTintColor.blueF()
                                       alpha:glassTintColor.alphaF()];
        }

        /**
         * @brief Applies the custom corner radius to the layer of the container, or restores the
         *        original layer settings if no Liquid Glass effect with a radius is active.
         */

        void setContainerRadius(NSView *container, qreal glassCornerRadius) {
            if (!container)
                return;

            const bool needsCustomRadius = glassCornerRadius > 0;
            if (!needsCustomRadius && !glassContainerLayerStateCaptured)
                return;
            if (!glassContainerLayerStateCaptured) {
                originalGlassContainerWantsLayer = container.wantsLayer;
                if (container.layer) {
                    originalGlassContainerCornerRadius = container.layer.cornerRadius;
                    originalGlassContainerMasksToBounds = container.layer.masksToBounds;
                }
                glassContainerLayerStateCaptured = true;
            }

            container.wantsLayer = needsCustomRadius || originalGlassContainerWantsLayer;
            if (auto layer = container.layer) {
                layer.cornerRadius =
                    needsCustomRadius ? glassCornerRadius : originalGlassContainerCornerRadius;
                layer.masksToBounds = needsCustomRadius ? YES : originalGlassContainerMasksToBounds;
            }
            if (!needsCustomRadius) {
                container.wantsLayer = originalGlassContainerWantsLayer;
                glassContainerLayerStateCaptured = false;
            }
        }

        bool glassContainerLayerStateCaptured = false;
        BOOL originalGlassContainerWantsLayer = NO;
        CGFloat originalGlassContainerCornerRadius = 0;
        BOOL originalGlassContainerMasksToBounds = NO;

        Q_DISABLE_COPY_MOVE(CocoaGlassEffect)
    };

    CocoaGlassEffect::~CocoaGlassEffect() = default;

    /** @brief Configures the blur view and returns whether the view exists. */
    static bool showBlurView(NSVisualEffectView *view) {
        if (!view)
            return false;
        view.frame = [view.superview bounds];
        view.hidden = NO;
        view.material = NSVisualEffectMaterialUnderWindowBackground;
        view.blendingMode = NSVisualEffectBlendingModeBehindWindow;
        view.state = NSVisualEffectStateActive;
        // The view inherits the appearance of the window, which follows the color scheme.
        view.appearance = nil;
        return true;
    }

    /**
     * @brief Visual effect views of the effects of one attached window.
     *
     * The views are siblings below the content view of Qt. The window and the content view become
     * transparent while an effect is active, and the Liquid Glass effect changes the layer of the
     * container of the views for a custom corner radius. The class records the original values
     * before the first change and restores them when no effect remains active and in restore().
     */
    class CocoaWindowEffects final {
    public:
        explicit CocoaWindowEffects(NSView *view) : nsview(view) {
        }

        ~CocoaWindowEffects();

        /** @brief Returns whether the running system provides the Liquid Glass views. */
        [[nodiscard]] static bool isGlassEffectAvailable() {
            return glassEffectViewClass() != nil;
        }

        /**
         * @brief Applies an effect with its tint and corner radius.
         *
         * @return Whether the effect is in effect afterwards. NoEffect always succeeds.
         */
        bool apply(WindowChrome::Effect effect, const QColor &tint, qreal cornerRadius) {
            const bool blur = effect == WindowChrome::Blur;
            const bool glass =
                effect == WindowChrome::LiquidGlass || effect == WindowChrome::LiquidGlassClear;
            if (!blur && !glass && effect != WindowChrome::NoEffect)
                return false;
            if (glass && !isGlassEffectAvailable())
                return false;

            // The previous view is hidden first, because the two effects are exclusive.
            if (!blur)
                hideView(findEffectView(blurEffectViewClass(), blurIdentifier(), false));
            if (!glass) {
                if (auto glassView =
                        findEffectView(glassEffectViewClass(), glassIdentifier(), false)) {
                    glassView.hidden = YES;
                }
                glassEffect.restore([nsview superview]);
            }

            if (effect == WindowChrome::NoEffect) {
                setWindowTransparent(false);
                return true;
            }
            if (!setWindowTransparent(true))
                return false;

            if (blur)
                return showBlurView(reinterpret_cast<NSVisualEffectView *>(
                    findEffectView(blurEffectViewClass(), blurIdentifier(), true)));

            bool created = false;
            NSView *view =
                findEffectView(glassEffectViewClass(), glassIdentifier(), true, &created);
            return glassEffect.show(view, created, effect, tint, cornerRadius);
        }

        /**
         * @brief Removes the effect views and restores the window, the content view and the
         *        container.
         */
        void restore() {
            glassEffect.restore([nsview superview]);
            for (auto view : {findEffectView(blurEffectViewClass(), blurIdentifier(), false),
                              findEffectView(glassEffectViewClass(), glassIdentifier(), false)}) {
                [view removeFromSuperview];
            }
            setWindowTransparent(false);
        }

    private:
        [[nodiscard]] static NSString *blurIdentifier() {
            return @"QWindowKitBlurEffectView";
        }

        [[nodiscard]] static NSString *glassIdentifier() {
            return @"QWindowKitGlassEffectView";
        }

        [[nodiscard]] static Class blurEffectViewClass() {
            static Class visualEffectViewClass = NSClassFromString(@"NSVisualEffectView");
            return visualEffectViewClass;
        }

        [[nodiscard]] static Class glassEffectViewClass() {
            if (@available(macOS 26.0, *)) {
                static Class viewClass = NSClassFromString(@"NSGlassEffectView");
                return viewClass;
            }
            return nil;
        }

        static void hideView(NSView *view) {
            view.hidden = YES;
        }

        /**
         * @brief Returns the effect view of a class with an identifier below the content view.
         *
         * If the view is absent and @a create is true, the function creates it and inserts it
         * below the content view. Returns nil if the class is unavailable, if the content view has
         * no superview, and if the view is absent and not created.
         */
        NSView *findEffectView(Class viewClass, NSString *identifier, bool create,
                               bool *created = nullptr) {
            if (!viewClass)
                return nil;
            NSView *container = [nsview superview];
            if (!container)
                return nil;

            for (NSView *subview in [container subviews]) {
                if ([subview.identifier isEqualToString:identifier] &&
                    [subview isKindOfClass:viewClass]) {
                    return subview;
                }
            }
            if (!create)
                return nil;

            NSView *effectView = [[viewClass alloc] initWithFrame:container.bounds];
            effectView.identifier = identifier;
            effectView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            effectView.wantsLayer = YES;
            effectView.layer.opaque = NO;

            [container addSubview:effectView positioned:NSWindowBelow relativeTo:nsview];
            [effectView release];
            if (created)
                *created = true;
            return effectView;
        }

        /**
         * @brief Clears the background of the window and of the content view, or restores the
         *        original backgrounds.
         *
         * The effect views below the content view are visible only through a clear background.
         * The opacity of the window is not changed, because the window class of Qt reports the
         * opacity of the surface format, therefore the application requests a translucent
         * surface. Returns false if the content view has no window.
         */
        bool setWindowTransparent(bool transparent) {
            auto nswindow = [nsview window];
            if (!nswindow)
                return !transparent;
            if (transparent == transparencyApplied)
                return true;
            if (transparent) {
                [originalBackgroundColor release];
                originalBackgroundColor = [nswindow.backgroundColor retain];
                nswindow.backgroundColor = NSColor.clearColor;
                originalWantsLayer = nsview.wantsLayer;
                nsview.wantsLayer = YES;
                originalLayerOpaque = nsview.layer.opaque;
                CGColorRelease(originalLayerBackgroundColor);
                originalLayerBackgroundColor = CGColorRetain(nsview.layer.backgroundColor);
                nsview.layer.opaque = NO;
                nsview.layer.backgroundColor = NSColor.clearColor.CGColor;
            } else {
                nswindow.backgroundColor = originalBackgroundColor;
                [originalBackgroundColor release];
                originalBackgroundColor = nil;
                /*
                 * The layer of the content view belongs to Qt, therefore its opacity and its
                 * background return to the values that Qt has set.
                 */
                nsview.layer.backgroundColor = originalLayerBackgroundColor;
                nsview.layer.opaque = originalLayerOpaque;
                CGColorRelease(originalLayerBackgroundColor);
                originalLayerBackgroundColor = nullptr;
                nsview.wantsLayer = originalWantsLayer;
            }
            transparencyApplied = transparent;
            return true;
        }

        Q_DISABLE_COPY_MOVE(CocoaWindowEffects)

        /** @brief Content view of Qt, which the proxy retains. */
        NSView *nsview;

        CocoaGlassEffect glassEffect;

        bool transparencyApplied = false;
        NSColor *originalBackgroundColor = nil;
        BOOL originalWantsLayer = NO;
        BOOL originalLayerOpaque = NO;
        CGColorRef originalLayerBackgroundColor = nullptr;
    };

    CocoaWindowEffects::~CocoaWindowEffects() {
        [originalBackgroundColor release];
        CGColorRelease(originalLayerBackgroundColor);
    }

    /**
     * @brief Native close, minimize and zoom buttons of one attached window.
     *
     * The class applies the requested visibility, which AppKit can change again, and centers the
     * buttons in the area of the item with the role NativeButtonArea. AppKit can call back into
     * the proxy during a change of a button, therefore each step checks the lifetime of the proxy
     * before it continues.
     */
    class CocoaSystemButtons final {
    public:
        CocoaSystemButtons(NSView *view, WindowChromePrivate *host,
                           std::shared_ptr<std::atomic_bool> lifetime)
            : nsview(view), host(host), lifetimeToken(std::move(lifetime)) {
            buttonObserver = [[QWK_NSButtonObserver alloc] initWithButtons:this];
        }

        ~CocoaSystemButtons();

        /** @brief Sets the requested visibility of the buttons and positions visible buttons. */
        void setSystemButtonVisible(bool visible) {
            const auto alive = lifetimeToken;
            systemButtonVisible = visible;
            setButtonsVisible(hasButtonVisible());
            if (!alive->load(std::memory_order_acquire) || !systemButtonVisible)
                return;
            updateSystemButtonRect();
        }

        /** @brief Reads the area of the buttons again and positions the buttons. */
        void updateArea() {
            const auto alive = lifetimeToken;
            hasArea = !area().isEmpty();
            [buttonObserver setObservesFrames:hasArea];
            if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                return;
            if (!hasArea)
                restorePositions();
            else if (systemButtonVisible)
                updateSystemButtonRect();
        }

        /**
         * @brief Schedules one positioning of the buttons after the current layout pass of AppKit.
         *
         * AppKit moves the buttons one at a time during the layout of the title bar. The custom
         * area is restored after the layout returns, and the notifications of all buttons are
         * coalesced into one update.
         */
        void requestSystemButtonRectUpdate() {
            if (!hasArea || !systemButtonVisible || updatingSystemButtonRect ||
                systemButtonRectUpdatePending) {
                return;
            }
            systemButtonRectUpdatePending = true;
            const auto token = lifetimeToken;
            dispatch_async(dispatch_get_main_queue(), ^{
                if (!token->load(std::memory_order_acquire)) {
                    return;
                }
                systemButtonRectUpdatePending = false;
                updateSystemButtonRect();
            });
        }

        /** @brief Centers the buttons in the area of the item with the role NativeButtonArea. */
        void updateSystemButtonRect() {
            const auto alive = lifetimeToken;
            const auto isCurrent = [this, alive] {
                return alive->load(std::memory_order_acquire) && hasButtonVisible();
            };
            // AppKit positions the buttons while the window is in native full screen mode.
            if (!hasArea || !isCurrent() || updatingSystemButtonRect ||
                ([nsview window].styleMask & NSWindowStyleMaskFullScreen)) {
                return;
            }
            const auto &buttons = systemButtons();
            NSButton *leftButton = buttons[0];
            NSButton *midButton = buttons[1];
            NSButton *rightButton = buttons[2];

            /*
             * standardWindowButton: returns nil for a button that the window does not have, and no
             * NSWindow exists before the window is realized. A message to nil returns a zeroed
             * NSRect, which would collapse the layout onto a title bar of zero height. The geometry
             * is therefore anchored on an existing button, preferably the middle one.
             */
            NSButton *refButton = midButton ? midButton : (leftButton ? leftButton : rightButton);
            if (!refButton)
                return;
            auto titlebar = refButton.superview;
            if (!titlebar)
                return;
            const CGFloat titlebarHeight = titlebar.frame.size.height;

            /*
             * The gap between two adjacent buttons can only be measured if at least two buttons
             * exist. With fewer buttons, no gap is required.
             */
            CGFloat spacing = 0;
            if (leftButton && midButton) {
                spacing = midButton.frame.origin.x - leftButton.frame.origin.x;
            } else if (midButton && rightButton) {
                spacing = rightButton.frame.origin.x - midButton.frame.origin.x;
            } else if (leftButton && rightButton) {
                spacing = (rightButton.frame.origin.x - leftButton.frame.origin.x) / 2;
            }

            const auto width = refButton.frame.size.width;
            const auto height = refButton.frame.size.height;

            /*
             * An item of Qt Quick can be detached, destroyed or moved to another window. The
             * native layout remains unchanged until the host reports a usable area again.
             */
            const QRect rect = area();
            if (rect.isEmpty() || !isCurrent())
                return;
            QPoint center = rect.center();

            // The origin of the NSWindow coordinate system is the lower left corner.
            center.ry() = int(titlebarHeight) - center.y();

            const NSPoint centerOrigin = {
                center.x() - width / 2,
                center.y() - height / 2,
            };

            const auto moveButton = [this, &buttons](size_t index, NSPoint origin) {
                NSButton *button = buttons[index];
                auto &saved = positions[index];
                // A later layout by AppKit supersedes the previously saved native origin.
                if (saved.button != button || !NSEqualPoints(button.frame.origin, saved.applied))
                    saved = {button, button.frame.origin, origin};
                saved.applied = origin;
                if (!NSEqualPoints(button.frame.origin, origin))
                    [button setFrameOrigin:origin];
            };

            /*
             * The frame notifications caused by this pass must not schedule another pass. A
             * callback during a move can end the pass early, and the flag must not remain set.
             */
            updatingSystemButtonRect = true;
            const auto resetUpdating = qScopeGuard([this, alive] {
                if (alive->load(std::memory_order_acquire))
                    updatingSystemButtonRect = false;
            });
            if (midButton) {
                moveButton(1, centerOrigin);
                if (!isCurrent()) [[unlikely]]
                    return;
            }
            if (leftButton) {
                moveButton(0, {centerOrigin.x - spacing, centerOrigin.y});
                if (!isCurrent()) [[unlikely]]
                    return;
            }
            if (rightButton) {
                moveButton(2, {centerOrigin.x + spacing, centerOrigin.y});
            }
        }

        /** @brief Returns the close, minimize and zoom buttons, or nil entries if absent. */
        [[nodiscard]] std::array<NSButton *, 3> systemButtons() const {
            auto nswindow = [nsview window];
            if (!nswindow) {
                return {nil, nil, nil};
            }
            return {
                [nswindow standardWindowButton:NSWindowCloseButton],
                [nswindow standardWindowButton:NSWindowMiniaturizeButton],
                [nswindow standardWindowButton:NSWindowZoomButton],
            };
        }

        /**
         * @brief Sets the visibility of the buttons without reacting to the resulting
         *        notifications.
         */
        void setButtonsVisible(bool visible) {
            const auto alive = lifetimeToken;
            const auto revision = ++buttonVisibilityRevision;
            const bool previousCheck = checkButton;
            checkButton = false;
            const auto restoreCheck = qScopeGuard([this, alive, previousCheck] {
                if (alive->load(std::memory_order_acquire))
                    checkButton = previousCheck;
            });

            for (NSButton *button : systemButtons()) {
                button.hidden = !visible;
                if (!alive->load(std::memory_order_acquire) || buttonVisibilityRevision != revision)
                    return;
            }
        }

        /**
         * @brief Applies the requested visibility to the buttons, observes them, and positions
         *        them.
         *
         * AppKit can lay out the buttons again during the first display cycle of the window.
         */
        void attachButtons() {
            const auto alive = lifetimeToken;
            setButtonsVisible(hasButtonVisible());
            if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                return;
            NSMutableArray<NSButton *> *array = [NSMutableArray arrayWithCapacity:3];
            for (NSButton *button : systemButtons()) {
                if (button)
                    [array addObject:button];
            }
            [buttonObserver attach:array];
            updateArea();
        }

        /** @brief Stops the observation and makes the buttons visible again. */
        void detachButtons() {
            const auto alive = lifetimeToken;
            [buttonObserver detach];
            exitingFullScreen = false;
            hasArea = false;
            restorePositions();
            if (alive->load(std::memory_order_acquire))
                setButtonsVisible(true);
        }

        void beginFullScreenExit() {
            if (!hasArea || !systemButtonVisible)
                return;
            /*
             * AppKit keeps the system buttons at their default positions during the
             * exit-fullscreen animation, therefore they are hidden until the animation
             * finishes.
             */
            exitingFullScreen = true;
            setButtonsVisible(false);
        }
        void finishFullScreenExit() {
            // The custom area can disappear during the animation. Always release suppression.
            exitingFullScreen = false;
            const auto alive = lifetimeToken;
            setButtonsVisible(systemButtonVisible);
            if (alive->load(std::memory_order_acquire))
                updateSystemButtonRect();
        }
        void resized() {
            if (hasArea && systemButtonVisible)
                updateSystemButtonRect();
        }
        [[nodiscard]] bool hasButtonVisible() const {
            return systemButtonVisible && !exitingFullScreen;
        }

        [[nodiscard]] bool hasCheckButton() const {
            return checkButton;
        }

        [[nodiscard]] bool hasSystemButtonArea() const {
            return hasArea;
        }

    private:
        struct ButtonPosition {
            NSButton *button = nil;
            NSPoint original = {};
            NSPoint applied = {};
        };
        std::array<ButtonPosition, 3> positions{};

        /** @brief Restores only positions still owned by this layout on the same native buttons. */
        void restorePositions() {
            const auto alive = lifetimeToken;
            const auto saved = std::exchange(positions, {});
            const auto buttons = systemButtons();
            if ([nsview window].styleMask & NSWindowStyleMaskFullScreen)
                return;
            for (size_t i = 0; i < buttons.size(); ++i) {
                NSButton *button = buttons[i];
                if (button && button == saved[i].button &&
                    NSEqualPoints(button.frame.origin, saved[i].applied))
                    [button setFrameOrigin:saved[i].original];
                if (!alive->load(std::memory_order_acquire) || hasArea)
                    return;
            }
        }

        [[nodiscard]] QRect area() const {
            return host->roleRect(WindowChrome::NativeButtonArea);
        }

        Q_DISABLE_COPY_MOVE(CocoaSystemButtons)

        /** @brief Content view of Qt, which the proxy retains. */
        NSView *nsview;
        WindowChromePrivate *const host;
        QWK_NSButtonObserver *buttonObserver = nil;

        /** @brief Lifetime of the proxy, which owns the buttons. */
        const std::shared_ptr<std::atomic_bool> lifetimeToken;

        bool systemButtonVisible = true;
        bool exitingFullScreen = false;
        bool hasArea = false;
        bool checkButton = true;
        bool updatingSystemButtonRect = false;
        bool systemButtonRectUpdatePending = false;
        quint64 buttonVisibilityRevision = 0;
    };

    CocoaSystemButtons::~CocoaSystemButtons() {
        [buttonObserver release];
    }

    /**
     * @brief Native state of one attached window, keyed by its content view in g_proxyList.
     *
     * The proxy hides the title text, which Qt keeps visible, and shows it again in native full
     * screen mode, where AppKit shows the title bar above the content. CocoaSystemButtons manages
     * the native buttons and CocoaWindowEffects the effect views. restore() returns the window to
     * the state before the attachment.
     */
    struct NSWindowProxy final {
        NSWindowProxy(NSView *macView, CocoaBackend *backend) : backend(backend), effects(macView) {
            nsview = [macView retain];

            observer = [[QWK_NSViewObserver alloc] initWithProxy:this];
            [nsview addObserver:observer
                     forKeyPath:@"window"
                        options:NSKeyValueObservingOptionNew | NSKeyValueObservingOptionPrior
                        context:nil];

            buttons.emplace(nsview, backend->host(), lifetimeToken);
        }

        ~NSWindowProxy();

        /** @brief Returns the AppKit notifications and their corresponding proxy operations. */
        [[nodiscard]] static const auto &notifications() {
            struct Notification {
                NSNotificationName name;
                void (*handle)(NSWindowProxy &);
            };
            static const Notification entries[] = {
                {NSWindowDidResizeNotification,
                 [](NSWindowProxy &proxy) { proxy.buttons->resized(); }             },
                {NSWindowWillExitFullScreenNotification,
                 [](NSWindowProxy &proxy) {
                     const auto alive = proxy.lifetimeToken;
                     [proxy.nsview window].titleVisibility = NSWindowTitleHidden;
                     if (alive->load(std::memory_order_acquire))
                         proxy.buttons->beginFullScreenExit();
                 }                                                                  },
                {NSWindowDidExitFullScreenNotification,
                 [](NSWindowProxy &proxy) { proxy.buttons->finishFullScreenExit(); }},
                {NSWindowDidEnterFullScreenNotification,
                 [](NSWindowProxy &proxy) {
                     [proxy.nsview window].titleVisibility = NSWindowTitleVisible;
                 }                                                                  },
            };
            return entries;
        }

        [[nodiscard]] std::shared_ptr<std::atomic_bool> lifetimeGuard() const {
            return lifetimeToken;
        }

        CocoaSystemButtons &windowButtons() {
            return *buttons;
        }

        CocoaWindowEffects &windowEffects() {
            return effects;
        }

        /**
         * @brief Releases the previous NSWindow before the content view leaves its hierarchy.
         *
         * The WId identifies the view. Qt can replace the window without changing that WId.
         * Restoring the view after the change would apply the old background to the new window.
         */
        void windowWillChange() {
            ++windowRevision;
            if ([nsview window])
                restore(backend->host()->shouldRestoreNativeState());
        }

        /** @brief Applies the current settings after a change of the native window. */
        void windowChanged() {
            const auto alive = lifetimeToken;
            if (![nsview window]) {
                backend->setActiveEffect(WindowChrome::NoEffect);
                return;
            }
            applyTitleBar();
            if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                return;
            const ChromeSettings settings = backend->host()->settings();
            backend->applySettings(settings, ChromeSettings::AllFields);
        }

        /**
         * @brief Hides the title text and attaches the native buttons.
         *
         * The buttons are attached in the next run of the main queue, because AppKit lays out the
         * title bar again during the first display cycle of the window.
         */
        void applyTitleBar() {
            auto nswindow = [nsview window];
            if (!nswindow)
                return;
            const auto token = lifetimeToken;
            const auto revision = windowRevision;
            nswindow.titleVisibility = (nswindow.styleMask & NSWindowStyleMaskFullScreen)
                                           ? NSWindowTitleVisible
                                           : NSWindowTitleHidden;
            dispatch_async(dispatch_get_main_queue(), ^{
                if (!token->load(std::memory_order_acquire) || revision != windowRevision)
                    return;
                buttons->attachButtons();
            });
        }

        /**
         * @brief Restores the title text, the native buttons and the effects of the window.
         *
         * @param cosmetic Whether the visible state is restored. A window whose host is being
         *        destroyed is only released.
         */
        void restore(bool cosmetic) {
            if (!cosmetic)
                return;
            const auto alive = lifetimeToken;
            buttons->detachButtons();
            if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                return;
            effects.restore();
            if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                return;
            if (auto nswindow = [nsview window])
                nswindow.titleVisibility = NSWindowTitleVisible;
        }

    private:
        Q_DISABLE_COPY_MOVE(NSWindowProxy)

        CocoaBackend *const backend;
        quint64 windowRevision = 0;
        NSView *nsview = nil;
        QWK_NSViewObserver *observer = nil;

        std::shared_ptr<std::atomic_bool> lifetimeToken = std::make_shared<std::atomic_bool>(true);

        // Constructed after nsview and destroyed before nsview is released.
        std::optional<CocoaSystemButtons> buttons = std::nullopt;

        CocoaWindowEffects effects;
    };

    NSWindowProxy::~NSWindowProxy() {
        lifetimeToken->store(false, std::memory_order_release);

        buttons.reset();

        [nsview removeObserver:observer forKeyPath:@"window"];
        [observer release];

        [nsview release];
    }

    /**
     * @brief Process-wide hooks that exist while at least one proxy exists.
     *
     * install() replaces @c mouseDownCanMoveWindow of the view class of Qt and creates the observer
     * of the window notifications. uninstall() restores the original implementation when the last
     * proxy is released.
     *
     * The style mask and the transparent title bar need no hooks, because Qt keeps
     * @c Qt::ExpandedClientAreaHint and @c Qt::NoTitleBarBackgroundHint in the style mask itself.
     * The view of Qt returns NO from @c mouseDownCanMoveWindow only while it is opaque, and the
     * effects require a transparent window, in which a press on the caption would otherwise move
     * the window before the caption filter receives it.
     */
    class CocoaProcessHooks final {
    public:
        static void install(Class nativeViewClass) {
            viewClass = nativeViewClass;
            // NSView declares the method, therefore only an unexpected view class lacks it.
            if (Method method =
                    class_getInstanceMethod(viewClass, @selector(mouseDownCanMoveWindow))) {
                oldMouseDownCanMoveWindow =
                    reinterpret_cast<mouseDownCanMoveWindowPtr>(method_getImplementation(method));
                class_replaceMethod(viewClass, @selector(mouseDownCanMoveWindow),
                                    reinterpret_cast<IMP>(mouseDownCanMoveWindow),
                                    method_getTypeEncoding(method));
            }

            windowObserver = [[QWK_NSWindowObserver alloc] init];
        }

        static void uninstall() {
            Method method = class_getInstanceMethod(viewClass, @selector(mouseDownCanMoveWindow));
            if (method && oldMouseDownCanMoveWindow) {
                class_replaceMethod(viewClass, @selector(mouseDownCanMoveWindow),
                                    reinterpret_cast<IMP>(oldMouseDownCanMoveWindow),
                                    method_getTypeEncoding(method));
            }
            oldMouseDownCanMoveWindow = nil;
            viewClass = Nil;

            [windowObserver release];
            windowObserver = nil;
        }

    private:
        CocoaProcessHooks() = delete;
        Q_DISABLE_COPY_MOVE(CocoaProcessHooks)

        /**
         * @brief Returns NO for the content view of an attached window, because the caption filter
         *        determines which part of the content moves the window.
         */
        static BOOL mouseDownCanMoveWindow(id obj, SEL sel) {
            if (g_proxyList->contains(reinterpret_cast<WId>(obj))) {
                return NO;
            }
            return oldMouseDownCanMoveWindow(obj, sel);
        }

        static inline Class viewClass = Nil;
        static inline QWK_NSWindowObserver *windowObserver = nil;

        using mouseDownCanMoveWindowPtr = BOOL (*)(id, SEL);
        static inline mouseDownCanMoveWindowPtr oldMouseDownCanMoveWindow = nil;
    };

    /** @brief Creates and registers the proxy of a content view, and installs the hooks first. */
    static NSWindowProxy *createWindowProxy(WId windowId, CocoaBackend *backend) {
        NSView *nsview = reinterpret_cast<NSView *>(windowId);
        if (g_proxyList->isEmpty()) {
            CocoaProcessHooks::install([nsview class]);
        }
        const auto proxy = new NSWindowProxy(nsview, backend);
        g_proxyList->insert(windowId, proxy);
        return proxy;
    }

    /** @brief Unregisters and deletes a proxy, and uninstalls the hooks after the last one. */
    static void releaseWindowProxy(WId windowId) {
        if (const auto proxy = g_proxyList->take(windowId)) {
            delete proxy;
        } else {
            return;
        }
        if (g_proxyList->isEmpty()) {
            CocoaProcessHooks::uninstall();
        }
    }

    CocoaBackend::CocoaBackend(BackendContext context)
        : PlatformBackend(context), m_inputFilter(std::make_unique<CaptionInputFilter>(this)) {
        connect(this, &PlatformBackend::nativeButtonAreaChanged, this, [this] {
            if (m_proxy)
                m_proxy->windowButtons().updateArea();
        });
    }

    CocoaBackend::~CocoaBackend() {
        detach();
    }

    Qt::WindowFlags CocoaBackend::requiredFlags() const {
        return Qt::ExpandedClientAreaHint | Qt::NoTitleBarBackgroundHint;
    }

    void CocoaBackend::attached() {
        /*
         * A registered proxy retains its view, therefore the address of a registered view is never
         * reused, and a window has one backend. An earlier implementation released a proxy that
         * was registered under the same address, which would have deleted the proxy of another
         * attached backend.
         */
        Q_ASSERT(!g_proxyList->contains(windowId()));
        m_proxy = createWindowProxy(windowId(), this);
        m_proxy->applyTitleBar();
    }

    void CocoaBackend::detached() {
        if (!m_proxy)
            return;
        const auto id = windowId();
        const auto proxy = std::exchange(m_proxy, nullptr);
        proxy->restore(m_host->shouldRestoreNativeState());
        releaseWindowProxy(id);
    }

    void CocoaBackend::applySettings(const ChromeSettings &settings,
                                     ChromeSettings::Fields fields) {
        if (!m_proxy)
            return;
        const auto alive = m_proxy->lifetimeGuard();
        if (fields & ChromeSettings::NativeButtonsVisibleField) {
            m_proxy->windowButtons().setSystemButtonVisible(settings.isNativeButtonsVisible());
            if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                return;
        }
        if (fields & (ChromeSettings::EffectField | ChromeSettings::EffectTintField |
                      ChromeSettings::EffectCornerRadiusField)) {
            const auto current = m_host->settings();
            const auto effect = current.effect();
            const bool applied = m_proxy->windowEffects().apply(effect, current.effectTint(),
                                                                current.effectCornerRadius());
            if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                return;
            if (!applied) {
                QWK_WARNING << "The effect" << effect << "is not available on this system";
                if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                    return;
                m_proxy->windowEffects().apply(WindowChrome::NoEffect, {}, 0);
                if (!alive->load(std::memory_order_acquire)) [[unlikely]]
                    return;
            }
            setActiveEffect(applied ? effect : WindowChrome::NoEffect);
        }
    }

    bool CocoaBackend::hasSystemBorder() const {
        // AppKit draws the frame of a titled window, also with a full-size content view.
        return true;
    }

    const BackendDescriptor cocoaBackendDescriptor = {
        "cocoa",
        [](const QString &platformName) { return platformName == u"cocoa"_s; },
        BackendDescriptor::construct<CocoaBackend>,
        [](WindowChrome::Effect effect) {
            switch (effect) {
                case WindowChrome::Blur:
                    return true;
                case WindowChrome::LiquidGlass:
                case WindowChrome::LiquidGlassClear:
                    return CocoaWindowEffects::isGlassEffectAvailable();
                default:
                    return false;
            }
        },
        [](WindowChrome::Feature feature) { return feature == WindowChrome::NativeButtons; },
    };

}

@implementation QWK_NSWindowObserver

- (instancetype)init {
    self = [super init];
    if (self) {
        for (const auto &entry : QWK::NSWindowProxy::notifications()) {
            [[NSNotificationCenter defaultCenter] addObserver:self
                                                     selector:@selector(windowChanged:)
                                                         name:entry.name
                                                       object:nil];
        }
    }
    return self;
}

- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    [super dealloc];
}

- (void)windowChanged:(NSNotification *)notification {
    NSWindow *window = notification.object;
    auto proxy = QWK::g_proxyList->value(reinterpret_cast<WId>(window.contentView));
    if (!proxy)
        return;
    for (const auto &entry : QWK::NSWindowProxy::notifications()) {
        if ([notification.name isEqualToString:entry.name]) {
            entry.handle(*proxy);
            return;
        }
    }
}

@end

@implementation QWK_NSViewObserver {
    QWK::NSWindowProxy *_proxy; // Weak reference
}

- (instancetype)initWithProxy:(QWK::NSWindowProxy *)proxy {
    if (self = [super init]) {
        _proxy = proxy;
    }
    return self;
}

- (void)observeValueForKeyPath:(NSString *)keyPath
                      ofObject:(id)object
                        change:(NSDictionary *)change
                       context:(void *)context {
    if ([keyPath isEqualToString:@"window"]) {
        if ([change[NSKeyValueChangeNotificationIsPriorKey] boolValue])
            _proxy->windowWillChange();
        else
            _proxy->windowChanged();
    }
}

@end

@implementation QWK_NSButtonObserver {
    QWK::CocoaSystemButtons *_owner;
    NSMutableArray<NSButton *> *_buttons;
    NSMutableArray<NSNumber *> *_originalFrameNotifications;
    BOOL _observesFrames;
}

- (instancetype)initWithButtons:(QWK::CocoaSystemButtons *)owner {
    if (self = [super init]) {
        _owner = owner;
        _buttons = [[NSMutableArray alloc] init];
        _originalFrameNotifications = [[NSMutableArray alloc] init];
    }
    return self;
}

- (void)dealloc {
    [self detach];
    [_buttons release];
    [_originalFrameNotifications release];
    [super dealloc];
}

- (void)detach {
    [self setObservesFrames:NO];
    for (NSButton *button in _buttons) {
        [button removeObserver:self forKeyPath:@"hidden"];
    }
    [_buttons removeAllObjects];
}

- (void)attach:(NSArray<NSButton *> *)buttons {
    [self detach];
    for (NSButton *button in buttons) {
        [button addObserver:self forKeyPath:@"hidden" options:0 context:nil];
        [_buttons addObject:button];
    }
    [self setObservesFrames:_owner->hasSystemButtonArea()];
}

- (void)setObservesFrames:(BOOL)enabled {
    if (_observesFrames == enabled) {
        return;
    }
    _observesFrames = enabled;
    NSNotificationCenter *center = [NSNotificationCenter defaultCenter];
    if (enabled) {
        for (NSButton *button in _buttons) {
            [_originalFrameNotifications addObject:@(button.postsFrameChangedNotifications)];
            button.postsFrameChangedNotifications = YES;
            [center addObserver:self
                       selector:@selector(buttonFrameDidChange:)
                           name:NSViewFrameDidChangeNotification
                         object:button];
        }
    } else {
        NSUInteger index = 0;
        for (NSButton *button in _buttons) {
            [center removeObserver:self name:NSViewFrameDidChangeNotification object:button];
            button.postsFrameChangedNotifications =
                [_originalFrameNotifications[index++] boolValue];
        }
        [_originalFrameNotifications removeAllObjects];
    }
}

- (void)buttonFrameDidChange:(NSNotification *)notification {
    _owner->requestSystemButtonRectUpdate();
}

- (void)observeValueForKeyPath:(NSString *)keyPath
                      ofObject:(id)object
                        change:(NSDictionary *)change
                       context:(void *)context {
    if (!_owner || !_owner->hasCheckButton())
        return;

    _owner->setButtonsVisible(_owner->hasButtonVisible());
}

@end
