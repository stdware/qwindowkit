<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Changelog

**Language:** English | [简体中文](./docs/CHANGELOG.zh-CN.md)

## 2.0.0 — Unreleased

Commit range: [`1.5.0..2.0`](https://github.com/stdware/qwindowkit/compare/1.5.0...2.0).

Version 2.0 replaces window agents with a single window chrome per window and requires Qt 6.9 or later and C++20. Support for Qt 5 and Windows versions before Windows 10 version 1809 has ended. See the [migration guide from 1.x to 2.0](./docs/Migration.md).

### Window behavior

- Window settings persist across native handle recreation. Disabling the chrome cancels pending input and restores the frame.
- Widgets and Quick support built-in title bars, custom hit tests, keyboard input and accessible button names. Qt Designer includes an optional title bar plugin.
- System button roles provide default actions, including stay-on-top and full screen.
- Windows adds frame color (#226), inactive border color and corner preferences. Applications can set the width of a client-side border.
- macOS adds regular and clear Liquid Glass, tint and corner radius on macOS 26 (#233). Custom frames use Qt's expanded client area and transparent title bar flags.
- The platform switches `QWK_DISABLE_FLICKER_WORKAROUND` and `QWK_DISABLE_SAFE_AREA_WORKAROUND` control the Windows resize and macOS safe-area adjustments (#255).

### Build and distribution

- CMake no longer depends on qmsetup (#257). Installed targets require a matching Qt minor version and expose only public headers.
- Native qmake projects and installed Qt modules replace manual `.pri` imports. MSBuild supports Visual Studio solution generation and per-configuration imports.
- Added xmake and Meson entry points, CPack archives and a local vcpkg overlay.
- The Quick installation includes QML tooling metadata. Static consumers receive resource initialization support.
- The API reference includes the enabled modules and the English and Simplified Chinese documentation. Documentation generation uses the C++ target settings even in mixed-language builds.

### Bug fixes

- Preserve Quick title bar hit testing and button activation when a closed `Drawer` leaves an empty overlay above the window content.
- Expose the Widgets maximize and full screen actions as command buttons to assistive technology. Support Enter activation and prevent transient changes to the checked state of the stay-on-top button if the action is declined.
- Prevent two simultaneous highlights during keyboard navigation of the Windows system menu.
- Prevent blank system menus on Windows 11 by disabling animation for the native popup.
- Keep thin custom borders visible and continuous around Windows 11 corners when system borders are disabled.
- Display Qt Quick window titles as plain text even if the title contains markup.
- Restrict native backends to their matching platform plugins to prevent invalid native handle access on offscreen platforms.
- Windows: preserve client geometry when installing custom frames, prevent window drift, and retain visibility when updating titles or icons. (#243)
- Windows: apply the custom frame only to the `WM_NCCALCSIZE` of the managed window, and preserve the backend across nested messages. (#258, #265)
- Windows: preserve the left-button state when forwarding caption clicks, and preserve queued caption button transitions. (#259, #267)
- Windows: fix overlapping top borders, and destroy the Qt Quick Windows 10 border item together with its window chrome. The Qt Quick border is drawn by a scene graph node, and the native border is drawn on the render thread without access to the backend. (#229, #252)
- Windows: restore the previous frame margins if an effect cannot be applied.
- Windows: keep the caption of windows with a fixed width or height draggable.
- Windows: keep the predecessor window procedure of each window, deliver `WM_NCDESTROY` to the original procedure chain, and stop system menu and native handle callbacks after the window or the backend is destroyed.
- Lifecycle: prevent crashes when a callback destroys a window, a window chrome, or an event dispatcher during event dispatch or inside the window procedure, and stop invoking an event filter repeatedly if it reinstalls itself during a dispatch.
- macOS: fix invalid window proxy access, handle unavailable system buttons, retain native views until proxy cleanup, and prevent crashes after the native button area is destroyed. (#234, #242, #255)
- Preserve macOS button placement and visibility after native layout and panel dismissal. Prevent safe-area insets from shifting widget content. (#131, #166, #228, #255)
- macOS: restore the Fill and Center actions of the window menu. (#235)
- macOS: track the Qt Quick native button area through the transforms of all its ancestors and across window changes.
- Correct X11 root coordinates and Wayland surface coordinates for system menu requests. Release X11 pointer grabs and handle unavailable native resources. (#213)
- Qt backend: compute the resize edges per axis for windows with a fixed width or height, and restore the complete cursor that the application had set when the resize cursor is no longer shown.
- The emulated resize, which macOS and window managers without a system resize use, stops the moved edge at the minimum and the maximum size of the window, so that the opposite edge stays.
- Manual window moves keep the grabbed point of the title bar on an available screen area, including negative coordinates on multi-monitor setups.
- Build and installation: fix macOS ARM64 consumers with recent Apple Clang and preserve output directory settings of a parent project. (#250)
- Build and installation: pass the static import macros of the MSBuild property sheet to the compiler, add the Windows system libraries to the qmake files of static builds, and install only the qmake files of the modules of the current configuration.
- Include static Quick resource objects in the install dependencies and resolve private Qt dependencies without changing consumer warning settings.
- Avoid duplicate static library entries on supported Apple linkers.
- Examples: preserve the custom Linux title bar and correct the QML window and effect configuration. (#239)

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

## 1.3.2 — 2025-02-09

Commit range: [`1.3.1..1.3.2`](https://github.com/stdware/qwindowkit/compare/1.3.1...1.3.2).

### Bug fixes

- Fix compilation with older Qt versions by avoiding unavailable surface type enum values. (#161)

## 1.3.1 — 2025-02-09

Commit range: [`1.3..1.3.1`](https://github.com/stdware/qwindowkit/compare/1.3...1.3.1).

The tag contains no functional changes or bug fixes and only corrects the project version metadata.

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

## 1.1 — 2024-04-30

Commit range: [`1.0.1..1.1`](https://github.com/stdware/qwindowkit/compare/1.0.1...1.1).

### Features and behavior changes

- Disable the Qt Quick module by default in CMake. `QWINDOWKIT_BUILD_QUICK` enables it.
- Allow mutable title bar and system button objects in agent change signals.

### Bug fixes

- Fix crashes when using multiple macOS windows.
- Fix window centering and native handle tracking when closing and showing a window again. (#34)
- Fix Qt Quick initialization, QML imports, and border painting with additional rendering backends.
- Improve the Windows 10 top border workaround and compatibility with Qt 6.6.1 frameless window handling. (#23)
- Use dynamically resolved Windows APIs correctly on older systems.
- Fix CMake package configuration, MSBuild integration, and builds with StyleAgent disabled.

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
