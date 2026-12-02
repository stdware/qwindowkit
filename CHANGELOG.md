# Changelog

**Language:** English | [简体中文](./docs/CHANGELOG.zh-CN.md)

Historical versions and dates follow the Git tags, including the original names `1.1`, `1.2`, and `1.3`. Each entry summarizes commits since the preceding tag; the first entry covers the initial implementation. Untagged development version bumps, including `1.5.1`, are included in the next release's changes. Internal work is condensed into one line per version.

## 1.6.0 — Unreleased

Commit range: [`1.5.0..18aa5cc`](https://github.com/stdware/qwindowkit/compare/1.5.0...18aa5cc).

### Features and behavior changes

- Add macOS Liquid Glass effects, including regular and clear styles, tint colors, and rounded corners. (#233)
- Add the `dwm-border-color` window attribute for Windows 11 border colors. (#226)
- Add the `no-system-menu` window attribute to disable the native Windows system menu.
- Keep macOS system buttons hidden when AppKit would otherwise show them again after closing a panel. (#228)
- Allow disabling the Windows resize flicker workaround with `QWK_DISABLE_FLICKER_WORKAROUND`.
- Allow disabling the macOS Widgets safe-area workaround with `QWK_DISABLE_SAFE_AREA_WORKAROUND`. (#255)
- Add a warning when setting up a window agent on an unsupported `QDockWidget`.
- Make `windowAttribute()` callable from QML, so that QML can read the window attributes it sets.
- Hit-test the area in which Qt delivers mouse input: Qt Quick items through their full transform, including ancestors, and their containment masks; widgets within the rectangles and masks of all their ancestors.
- Ignore disabled hit-test visible controls, widgets with `Qt::WA_TransparentForMouseEvents`, and the parts of system buttons outside the title bar in hit tests. A window without a title bar has no system buttons, and fully transparent controls still take part in hit tests. The complete rules are documented in the tutorial.
- Build without the qmsetup submodule. Output directories are set with `QWINDOWKIT_BUILD_DIR` or the individual `QWINDOWKIT_BUILD_*_DIR` variables, and tests are enabled with `QWINDOWKIT_BUILD_TESTS`. (#257)
- Add an FPS display to the Qt Quick example.
- Qt 6.3 and later: generate and install the QML module metadata `qmldir` and `QWKQuick.qmltypes` for Qt Creator and `qmllint`. The CMake package sets `QWindowKit_QML_IMPORT_PATH`, and the qmake `.pri` adds the installed directory to `QML_IMPORT_PATH`.
- The CMake package reports requested components that were not built before it looks for Qt, treats missing optional components as not found, and uses the Qt major version of the build, recorded in `QWindowKit_QT_VERSION_MAJOR`.
- macOS: a double-click on the custom title bar maximizes or restores the window only if `Qt::WindowMaximizeButtonHint` is set, as in the Qt fallback context.
- Setting an unknown or out-of-range system button role is ignored. `setTitleBar(nullptr)` removes the title bar. Every change of the title bar, including the first assignment, unsets the system buttons and hit-test visible controls and emits `systemButtonChanged(role, nullptr)` for each unset system button. Destroying the current title bar has the same effect as removing it and emits the title bar change signal with `nullptr`. (#270)
- A successful nested write of the same window attribute takes precedence over the outer call, which returns false, and window recreation replays each cached attribute at most once. Windows effect attributes return false if a required platform call fails.

### Compatibility

- Linux: the installed header `qwindowkit_linux.h` is replaced by `qwindowkit_x11.h` and `qwindowkit_wayland.h`. The Wayland context requires Qt 6.5 or later and the X11 context requires the `xcb` feature of Qt; other configurations use the Qt fallback context.
- Windows: `qwindowkit_windows.h` no longer includes the private Qt header `qwinregistry_p.h` and no longer provides `WindowsRegistryKey`. `QWK::Private::readRegistryDword()` reads `REG_DWORD` values and `REG_QWORD` values within the DWORD range.
- Private headers: the window context hook `virtual_hook()` is replaced by typed virtual functions, `WindowItemDelegate::window()` is removed, `WindowItemDelegate::containsScenePoint()` is added, and the dispatcher state moves to the new installed private header `eventdispatch_p.h`. `AbstractWindowContext::windowAttributeChanged()` no longer receives the previous value, the emulated Windows 10 border painting is removed, and `WidgetItemDelegate` and `QuickItemDelegate` store the cursor that they replace. The private headers `screenrectcallback_p.h`, `styleagentregistry_p.h`, `quicksystembuttonarea_p.h` and `qmltypes_p.h` are added. Code that subclasses private classes requires adaptation.
- Registrations made before the first `setTitleBar()` call are unset by that call, whereas 1.5.0 kept them. Applications register system buttons and hit-test visible controls after setting the title bar. (#270)
- Private headers: `WindowAgentBasePrivate` declares the pure virtual functions `notifyTitleBarReplaced()` and `notifyTitleBarDestroyed()` and is therefore abstract, and `AbstractWindowContext::removeTitleBar()` is added. (#270)
- CMake: `find_package(QWindowKit)` no longer sets `QT_VERSION_MAJOR` in the scope of the consumer. Consumers read `QWindowKit_QT_VERSION_MAJOR` instead.
- Qt Quick: with Qt 6.3 and later, the generated registration registers the `QWindowKit` QML module when the library is loaded. Static builds still require `QWK::registerTypes()`, which references the generated registration.
- `WindowAgentBase::SystemButton` has the fixed underlying type `int`. The change is source compatible.

### Bug fixes

- Windows: preserve client geometry when installing custom frames, prevent window drift, and retain visibility when updating titles or icons. (#243)
- Windows: apply the custom frame only to the managed window's `WM_NCCALCSIZE`, and preserve the window context across nested messages. (#258, #265)
- Windows: preserve the left-button state when forwarding caption clicks, and preserve queued caption button transitions. (#259, #267)
- Windows: fix overlapping top borders, and destroy the Qt Quick Windows 10 border item together with its agent. The Qt Quick border is drawn by a scene graph node, and the native border is drawn on the render thread without access to the window context. (#229, #252)
- Windows: keep explicitly set `extra-margins` and `dark-mode` attributes across native window recreation, and apply the activation margins of the Windows 10 border without changing the cached attribute.
- Windows: report failures of effect attributes, restore the previous frame margins if an effect cannot be applied, and keep newer material settings made by nested updates.
- Windows: keep the caption of windows with a fixed width or height draggable.
- Windows: keep the predecessor window procedure of each window, deliver `WM_NCDESTROY` to the original procedure chain, and stop system menu and native handle callbacks after the window or the context is destroyed.
- Windows: correct accent colors.
- Lifecycle: prevent crashes when a callback destroys a window, an agent, or an event dispatcher during event dispatch or inside the window procedure, and stop invoking an event filter repeatedly if it reinstalls itself during a dispatch.
- macOS: fix invalid window proxy access, handle unavailable system buttons, retain native views until proxy cleanup, and prevent crashes after the system button area is destroyed. (#234, #242, #255)
- macOS: preserve custom system button positions after native layout, and prevent safe-area insets from shifting widget content. (#131, #166, #255)
- macOS: restore the window menu's Fill and Center actions. (#235)
- macOS: track the Qt Quick system button area through the transforms of all its ancestors and across window changes, place the native buttons in the transformed area, and stop using an area callback that has been replaced or whose window has been destroyed.
- macOS: remove Cocoa method replacements that only forwarded calls.
- macOS and Windows: keep StyleAgent notifications safe if a receiver creates or destroys agents, and deliver the newest theme and accent color if a receiver triggers a nested notification.
- Linux: fix X11 system menu pointer grabs that freeze the UI, guard missing native resources, and correct Wayland menu coordinates, API availability checks, and native call signatures. (#213)
- Qt fallback: compute the resize edges per axis for windows with a fixed width or height, and restore the complete cursor that the application had set when the resize cursor is no longer shown.
- Manual window moves keep the grabbed point of the title bar on an available screen area, including negative coordinates on multi-monitor setups.
- Build and installation: fix Windows 7 builds and macOS ARM64 consumers with recent Apple Clang, preserve output directory settings of a parent project, and exclude the StyleAgent headers if StyleAgent is disabled. (#250)
- Build and installation: pass the static import macros of the MSBuild property sheet to the compiler, add the Windows system libraries to the qmake files of static builds, and install only the qmake files of the modules of the current configuration.
- Qt Quick: fix FPS sampling and builds with StyleAgent disabled.
- Examples: preserve the custom Linux title bar, correct QML window and effect configuration, and set up the QML window agent before registering the title bar and system buttons. (#239)

Other refactoring and optimizations, including dependency, documentation, test, and CI updates.

## 1.5.0 — 2026-01-18

Commit range: [`1.4.0..1.5.0`](https://github.com/stdware/qwindowkit/compare/1.4.0...1.5.0).

### Features and behavior changes

- Add Linux native system menu support for Qt 6 X11 and Wayland. (#203)
- Add StyleAgent accent color access and change notifications. (#205)
- Handle Windows non-client touch events. (#211)
- Show the window title in macOS fullscreen mode. (#197)
- Always build the Qt fallback window context.
- Allow Windows title bar maximize handling without requiring `Qt::WindowMaximizeButtonHint`. (#198)

### Bug fixes

- Fix manual window move and resize operations continuing after the mouse button is released.
- Improve the Windows 10 top border workaround and remove custom margin handling that caused geometry problems. (#48)
- Prevent hidden or disabled system buttons from intercepting title bar input. (#199)
- Fix builds with Qt 6.10.1 and later, Qt 6.11, Qt 5 on Linux, and `WIN32_LEAN_AND_MEAN` on Windows.
- Fix CMake variable handling and avoid overriding parent project settings when built as a subproject.

Other refactoring and optimizations, including dependency and documentation updates.

## 1.4.0 — 2025-05-23

Commit range: [`1.3.2..1.4.0`](https://github.com/stdware/qwindowkit/compare/1.3.2...1.4.0).

### Features

- Add an always-on-top button to the Widgets example title bar. (#162)

### Bug fixes

- Preserve window attributes and their application order across native handle recreation, and fix attribute updates.
- Windows: fix native title bars reappearing when window flags change, system menu action availability, and visual effect backgrounds. (#162)
- Windows: fix top border rendering and Qt Quick border thickness at high DPI. (#167)
- Correct title bar draggable area checks so system buttons do not start window dragging.
- macOS: make `setSystemButtonVisible` take effect and use the correct QVariant type API with Qt 6. (#175, #181)
- Fix possible Qt Quick crashes and problems reopening windows. (#179)
- Fix compatibility with older Windows SDKs and missing Windows API declarations.
- Build examples as GUI applications on Windows.

Other refactoring and optimizations, including dependency and documentation updates.

## 1.3.2 — 2025-02-09

Commit range: [`1.3.1..1.3.2`](https://github.com/stdware/qwindowkit/compare/1.3.1...1.3.2).

### Bug fixes

- Fix compilation with older Qt versions by avoiding unavailable surface type enum values. (#161)

## 1.3.1 — 2025-02-09

Commit range: [`1.3..1.3.1`](https://github.com/stdware/qwindowkit/compare/1.3...1.3.1).

No functional changes or bug fixes; this tag only corrects the project version metadata.

## 1.3 — 2025-02-09

Commit range: [`1.2..1.3`](https://github.com/stdware/qwindowkit/compare/1.2...1.3).

### Bug fixes

- Fix crashes involving child frameless windows and Windows native event handling. (#151)
- Fix Windows registry access with Qt 6.8.1. (#154)
- Correct DPI conversion when calculating Windows system metrics.
- Prevent unwanted native title bars when Windows visual effects are enabled, and reduce Direct3D resize flicker.
- Work around Windows 10 border layout issues at fractional display scaling.
- Reject Qt 6.6.0 and 6.6.1 builds affected by a critical upstream Windows windowing bug.
- Fix compilation and qmake integration issues, QML example behavior, and mutually exclusive visual effect selection in the Widgets example. (#137)

Other refactoring and optimizations, including dependency and documentation updates.

## 1.2 — 2024-09-10

Commit range: [`1.1..1.2`](https://github.com/stdware/qwindowkit/compare/1.1...1.2).

### Features and behavior changes

- Add Windows native system menu handling with window icon click behavior and mouse interaction.
- Improve fixed-width, fixed-height, and fixed-size window hit testing, and respect the maximize button hint.
- Adjust Qt 5 Quick hit-test API signatures to accept mutable items for QML compatibility. (#94)

### Bug fixes

- Fix macOS title bar buttons not displaying correctly. (#75)
- Fix native child widget handling and avoid aborting on unrecognized Windows hit-test results. (#125, #133)
- Automatically remove destroyed hit-test items from registrations.
- Fix compatibility with changes to `QObjectPrivate::threadData` in Qt 5.15 and later. (#98)
- Fix installed CMake dependency discovery, qmake static import macros, and MSBuild integration. (#81)
- Fix example window behavior and system menu event handling.

Other refactoring and optimizations, including dependency and documentation updates.

## 1.1 — 2024-04-30

Commit range: [`1.0.1..1.1`](https://github.com/stdware/qwindowkit/compare/1.0.1...1.1).

### Features and behavior changes

- Disable the Qt Quick module by default in CMake; enable it explicitly with `QWINDOWKIT_BUILD_QUICK`.
- Allow mutable title bar and system button objects in agent change signals.

### Bug fixes

- Fix crashes when using multiple macOS windows.
- Fix window centering and native handle tracking when closing and showing a window again. (#34)
- Fix Qt Quick initialization, QML imports, and border painting with additional rendering backends.
- Improve the Windows 10 top border workaround and compatibility with Qt 6.6.1 frameless window handling. (#23)
- Use dynamically resolved Windows APIs correctly on older systems.
- Fix CMake package configuration, MSBuild integration, and builds with StyleAgent disabled.

Other refactoring and optimizations, including dependency and documentation updates.

## 1.0.1 — 2024-01-01

Initial tagged version: [`c2e349f`](https://github.com/stdware/qwindowkit/tree/1.0.1).

### Features

- Introduce Qt Widgets and Qt Quick window agents with custom title bars, system buttons, draggable areas, and window moving and resizing.
- Add native Windows and macOS window contexts and a Qt fallback context for other platforms.
- Support Windows system menus, Windows 11 Snap Layouts, and optional Windows system borders with a Windows 10 top border workaround.
- Add Windows dark mode, Mica, Mica Alt, and Acrylic window attributes.
- Add custom macOS system button positioning, blur effects, and system appearance notifications.
- Provide StyleAgent theme notifications, window centering and raising APIs, and CMake, qmake, and MSBuild integration.

### Bug fixes

- Fix initial Windows title bar dragging, hover, hit testing, maximization, visibility, shadow, and top border issues, including Windows 7 window behavior. (#9)
- Fix macOS window and blur view behavior and Qt Quick integration issues.
- Fix Qt 5 compilation and establish Qt 5.12.8 compatibility.

Other refactoring and optimizations.
