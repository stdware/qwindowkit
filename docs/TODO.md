# TODO

## Wayland: `showSystemMenu()` may be passing the wrong coordinate space

**File:** `src/core/contexts/linuxwaylandcontext.cpp`
**Introduced by:** the Wayland/X11 backend contribution (Wing-summer), needs the original author's eyes.
**Status:** unverified — reported from code reading only, no Wayland machine was available to test.

`LinuxWaylandContext::virtual_hook()` forwards the incoming point straight to the
xdg-shell request:

```cpp
auto pos = static_cast<const QPoint *>(data);
xdg_toplevel_show_window_menu(toplevel, seat, serial, pos->x(), pos->y());
```

The point that arrives here is a **global** position. `AbstractWindowContext::showSystemMenu()`
is fed from `QtWindowEventFilter::sharedEventFilter()`, which passes
`getMouseEventGlobalPos(me)`, and the public `WindowAgentBase::showSystemMenu()` is documented
in terms of global coordinates too.

`xdg_toplevel.show_window_menu` is believed to expect **surface-local** coordinates (relative to
the top-left of the window geometry). If that is right, the menu pops up displaced by the
window's own position on screen, and the error disappears only when the window happens to sit at
the origin.

Circumstantial evidence that the two Linux backends disagree about what they are handed: the X11
path in `linuxx11context.cpp` treats the same argument as global and converts it to root
coordinates,

```cpp
qreal dpr = m_windowHandle->devicePixelRatio();
int root_x = qRound(pos->x() * dpr);
int root_y = qRound(pos->y() * dpr);
```

which is the correct thing to do for `_GTK_SHOW_WINDOW_MENU`. Both backends implement the same
hook and receive the same input, so at most one of them can be right.

### To check

1. Confirm against the xdg-shell protocol XML which coordinate space `show_window_menu` wants.
2. If it is surface-local, subtract the window position before sending, e.g.
   `*pos - m_windowHandle->position()`, and decide whether a device pixel ratio conversion is
   needed at all (Wayland surface-local coordinates are logical, so probably not).
3. Test with a window that is **not** at the top-left of the screen — the bug is invisible at the
   origin.

### Related, same file

`m_windowHandle` is passed to `nativeResourceForWindow()` without a null check. It happens to be
safe today because a null window yields a null `xdg_toplevel` and the function returns early, but
the X11 path had the same shape and did crash; it has since been given an explicit guard.

## Code without offline unit tests

**Directory:** `tests/unit/`
**Status:** recorded on 2026-12-02 after the unit test coverage extension. The suites run on the offscreen platform and were measured on macOS only.

The following code has no offline unit test, for the stated reasons:

- `Win32WindowContext`, `qwindowkit_windows.cpp`, `windows10borderhandler_p.h`, `widgetwindowagent_win.cpp`, `quickwindowagent_win.cpp` and `styleagent_win.cpp`: the code is compiled only on Windows, and its behavior depends on native window messages and DWM, which the offscreen platform does not provide. An offline test requires the message handling to be separated from the window procedure first.
- `CocoaWindowContext` and the platform hook of `styleagent_mac.mm`: the offscreen platform provides no `NSView` for a window handle, and its event dispatcher does not run the Core Foundation run loop that delivers distributed notifications.
- `LinuxX11Context`, `LinuxWaylandContext`, `qwindowkit_linux.cpp` and `styleagent_linux.cpp`: the code is compiled only on Linux, and neither development machine compiles it.

The resize-edge and cursor branch of `QtWindowContext` is compiled out on macOS. `tst_qtwindowcontext` executes the branch on Windows and Linux. On macOS, the branch was verified by temporarily disabling the macOS branch in `qtwindowcontext.cpp` and in the test.

Known defects on `main` are deliberately not asserted by the tests, because an assertion would encode the defect:

- `QuickItemDelegate::mapGeometryToScene()` maps the item origin to the scene but keeps the untransformed item size, therefore scaled or rotated items have a wrong hit-test rectangle. The `safe-fixes` branch fixes this in `0032de2`.
- The Quick system button area is not updated if an ancestor item moves, because only the area item itself is observed. The `safe-fixes` branch fixes this in `8cd738b`.
- `notifyAllStyleAgents()` in `styleagent_mac.mm` iterates the agent registry while a signal receiver may destroy an agent, and it calls `notifyAccentColorChanged()` on an agent that the theme signal may already have destroyed. The `safe-fixes` branch fixes this in `551a97e`.

`AbstractWindowContext::DefaultColorsHook` has no caller and is not tested. Its colors are converted through `QColor(QRgb)`, which discards the alpha channel. The `safe-fixes` branch removes the hook in `0aefde1`.

## Documentation install ignores `DESTDIR`

**File:** `cmake/AddDoxygenDocs.cmake`
**Status:** unchanged behavior, carried over from `qm_setup_doxygen` of qmsetup.

The installation rule of the documentation runs Doxygen with an output directory derived from `CMAKE_INSTALL_PREFIX` alone. `cmake --install` with `DESTDIR` set therefore writes the HTML and the tag file outside the staging directory, while every other installed file is staged. Prefixing the output directory with `$ENV{DESTDIR}` fixes it on Unix. The fix is deferred because the migration from qmsetup keeps the installation behavior unchanged, and because no staged installation with the documentation enabled has been tested.
