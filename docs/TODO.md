# TODO

## Wayland: system menu coordinates are unverified

**File:** `src/core/contexts/waylandcontext.cpp`
**Introduced by:** the Wayland/X11 backend contribution (Wing-summer).
**Status:** changed from code reading only. No Wayland machine has tested the current implementation.

`AbstractWindowContext::showSystemMenu()` receives a global position in Qt device-independent coordinates, both from `QtWindowEventFilter` and from the public `WindowAgentBase::showSystemMenu()`. `xdg_toplevel.show_window_menu` is understood to expect surface-local coordinates; this understanding has not been checked against the protocol XML. The former implementation forwarded the global position unchanged. If the understanding is correct, the former implementation displaced the menu by the window position, and the menu appeared correctly only for a window at the screen origin.

The current implementation maps the global position to window-local coordinates with `QWindow::mapFromGlobal()` and removes the Qt high-DPI scale factor with `QHighDpi::toNativeLocalPosition()`. The Wayland buffer scale is not applied, because surface-local coordinates are logical. The content origin equals the surface origin because `QtWindowContext` sets `Qt::FramelessWindowHint`. The implementation returns early if the window handle or the window is absent, because `showSystemMenu()` is public and can be called before the window is created.

The X11 implementation in `x11context.cpp` converts the same global position to root window coordinates by multiplying it with the device pixel ratio, which is the coordinate space of `_GTK_SHOW_WINDOW_MENU`.

### To check

1. Confirm against the xdg-shell protocol XML which coordinate space `show_window_menu` expects.
2. Show the system menu for a window that is not at the screen origin. The error of the former implementation is invisible at the origin.
3. Repeat with `QT_SCALE_FACTOR` set to a value other than 1, and with a fractional compositor scale.

## Code without offline unit tests

**Directory:** `tests/unit/`
**Status:** recorded on 2026-12-02 after the unit test coverage extension and updated after the port of the remaining `safe-fixes` commits. The suites run on the offscreen platform and were measured on macOS only.

The following code has no offline unit test, for the stated reasons:

- `Win32WindowContext`, `windows10borderhandler_p.h`, `widgetwindowagent_win.cpp`, `quickwindowagent_win.cpp` and `styleagent_win.cpp`: the code is compiled only on Windows, and its behavior depends on native window messages and DWM, which the offscreen platform does not provide. The native integration tests in `tests/windows/`, `tests/widgetborder/`, `tests/quickborder/` and `tests/fallbackcursor/` cover this code with real HWNDs. These tests are compiled and run only on Windows, and none of them has been run on Windows after the port to `main`.
- `Private::readRegistryDword()` in `qwindowkit_windows.cpp` is covered by `tst_windowsregistry`, which is compiled and run only on Windows. The test writes values under a volatile key below `HKEY_CURRENT_USER` and has not been run on the macOS development machine.
- `CocoaWindowContext` and the platform hook of `styleagent_mac.mm`: the offscreen platform provides no `NSView` for a window handle, and its event dispatcher does not run the Core Foundation run loop that delivers distributed notifications. The dispatch of the macOS StyleAgent registry and the system button area observer are covered through `tst_styleagent`, `tst_screenrectcallback` and `tst_quicksystembuttonarea`. The manual acceptance procedures in `tests/manual/` for title bar double-clicks and the removed Cocoa method replacements have not been performed. On macOS, the Widgets and Qt Quick examples were only started on the Cocoa platform for a few seconds without crashes.
- `X11Context`, `WaylandContext`, `qwindowkit_x11.cpp`, `qwindowkit_wayland.cpp` and `styleagent_linux.cpp`: the code is compiled only on Linux, and neither development machine compiles it.

The resize-edge and cursor branch of `QtWindowContext` is compiled out on macOS. `tst_qtwindowcontext` executes the branch on Windows and Linux, and `tests/fallbackcursor` executes the cursor restoration of both delegates on Windows. On macOS, both tests were verified by temporarily disabling the macOS branch in `qtwindowcontext.cpp` and in the test, and by registering `tests/fallbackcursor` temporarily. `tests/fallbackcursor` contains no Windows API call, but it is registered only on Windows, because its offscreen variant has not been run on Linux.

The receiver deletion in the `WinIdChange` event filters of `winidchangeeventfilter.cpp` and `widgetitemdelegate.cpp` is platform independent but covered only by `windows.windowlifetime`, which runs only on Windows. A test on the offscreen platform requires a substitute context that deletes the receiver from a shared event filter.

## Windows StyleAgent: nested notifications deliver stale values

**File:** `src/core/style/styleagent_win.cpp`
**Status:** found by code reading during the port of `551a97e`. Not reproduced.

`notifyAllStyleAgents()` on Windows iterates a snapshot of the agents and checks the membership of each agent before each signal, therefore a destroyed agent is never accessed. The function reads the theme and the accent color once before the loop. If a signal receiver processes a nested system notification, for example by running a modal event loop, the nested call delivers the new values, and the outer loop then continues to deliver the old values to the remaining agents, whose final state is stale. `styleagent_mac.mm` avoids this with `Private::StyleAgentRegistry`, which cancels an outdated batch. Using the same registry on Windows fixes the defect. The fix was not part of the port, because `551a97e` changes only macOS and the Windows code cannot be compiled on the development machine.

## Hit-test cases without handling

**File:** `src/quick/quickitemdelegate.cpp`
**Status:** recorded on 2026-12-02 after the transformed hit-test fix. Unverified against Qt input delivery.

Hit tests follow the full item transform and the containment mask in Qt Quick, and the rectangles, masks and `Qt::WA_TransparentForMouseEvents` of the widget and all its ancestors in Qt Widgets. Hidden and disabled items are ignored in both modules. The following case is not handled:

- An ancestor with `clip: true` in Qt Quick. Whether Qt Quick input delivery excludes points outside a clipping ancestor has not been verified for the supported Qt versions.

## Documentation install ignores `DESTDIR`

**File:** `cmake/AddDoxygenDocs.cmake`
**Status:** unchanged behavior, carried over from `qm_setup_doxygen` of qmsetup.

The installation rule of the documentation runs Doxygen with an output directory derived from `CMAKE_INSTALL_PREFIX` alone. `cmake --install` with `DESTDIR` set therefore writes the HTML and the tag file outside the staging directory, while every other installed file is staged. Prefixing the output directory with `$ENV{DESTDIR}` fixes it on Unix. The fix is deferred because the migration from qmsetup keeps the installation behavior unchanged, and because no staged installation with the documentation enabled has been tested.
