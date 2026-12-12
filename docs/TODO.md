<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Outstanding checks

## Build and integration

- Verify the installed MSBuild property sheet in a Visual Studio project with Qt VS Tools.
- On macOS and Linux, build and install with native qmake, xmake, Meson and the vcpkg overlay. Build independent applications from extracted CPack archives.
- On Mach-O and ELF, check automatic and explicit QML registration and Widgets host resolution in shared and static consumers with link-time optimization and dead code elimination.
- On macOS with Apple Clang and Linux with X11 and Wayland, check cross-module private implementation linkage, settings replay and border rendering.
- On Linux with Qt 6.9, 6.10 and 6.11, check GCC and Qt diagnostics, separate `.debug` files, stripping and the installed `$ORIGIN` RPATH.

## Continuous integration

- Verify the [GitHub Actions matrix](../.github/workflows/ci.yml), including Qt installation, test registration, C++20 consumers, packaging and independent integrations. Check the Windows toolchains and border configurations, Arch Linux container dependencies and macOS Xcode and SDK selection.
- Run the [vcpkg overlay workflow](../.github/workflows/vcpkg.yml) for both Windows triplets.

## Windows

- On Windows 10, run the [native suites](../tests/windows/README.md) and check automatic border handler selection, native border colors and dark frame restoration. Check whether `DwmGetWindowAttribute()` can read `DWMWA_USE_IMMERSIVE_DARK_MODE` for `Win32FrameAppearance::reapplyDarkFrame()`.
- On Windows 10 version 1809, check the system menu in light and dark Qt color schemes with the `AllowDarkModeForApp()` implementation at ordinal 135 of uxtheme.
- On Windows 11, open and dismiss Snap Layout in both examples with a physical pointer.
- Before changing the `DefWindowProcW` call for `WM_NCMOUSEMOVE`, verify physical pointer input on the non-client buttons across supported Windows versions.

## Linux

- Run the [Linux desktop tests](../tests/linux/README.md). Inspect drawn borders and system menu placement at `WindowIcon` in Widgets and Quick on X11 and Wayland.
- On X11, check native root coordinates on a secondary screen with `QT_SCALE_FACTOR=2` and behavior without window manager support for `_GTK_SHOW_WINDOW_MENU`.
- On Wayland, position the window away from the screen origin to distinguish surface-local from global coordinates. Check menu placement with a non-unit `QT_SCALE_FACTOR` and fractional compositor scaling.

## macOS

- With Qt 6.12.1, verify effect views and background restoration after display or reparenting if `QCocoaWindow::recreateWindowIfNeeded()` retains the `NSView` and replaces its `NSWindow`.
- Run the [Cocoa button checks](../tests/cocoa/README.md) and inspect both examples during full screen transitions, including visibility, area selection and restoration after area removal.
- Complete the [window lifecycle](../tests/manual/cocoa-hooks.md) and [physical double-click](../tests/manual/cocoa-doubleclick.md) acceptance matrices.

## Desktop input and accessibility

- On X11, Wayland and Cocoa, check the release sequence and cursor restoration after a window manager drag. Cover native and emulated drags if a move event arrives without the left button pressed.
- With a screen reader on each desktop, check keyboard traversal, announcements and actions for title bar buttons in both examples.
