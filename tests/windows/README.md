<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Windows integration tests

[Execution prerequisites](../README.md#selection) · [Registration](./CMakeLists.txt)

Use a Windows desktop with Qt Widgets, the Windows platform plugin and `QWINDOWKIT_FORCE_QT_BACKEND=OFF`. Enable Quick for QML cases and the examples for the `AppWindow.qml` case. The tests create native windows. Competing foreground windows can interrupt a native menu before its first idle message.

```sh
cmake --build build --config Release --target tst_win32windowproc tst_win32lifetime tst_win32effects tst_win32frame tst_win32hittest tst_win32input
ctest --test-dir build -C Release -R '^windows[.]' --output-on-failure --no-tests=error
```

## Window procedure chains

[`windows.windowproc`](./tst_win32windowproc.cpp) isolates each case in a child process. A hook must forward messages and return values through the correct per-window predecessor, preserve later subclasses, avoid cycles on reattachment and retire retained records at `WM_NCDESTROY`. Compare nested `WM_NCCALCSIZE` calls against non-nested geometry and return values on the same windows. Check callback order and depth during deletion, replacement and nested dispatch across managed and unmanaged windows.

Registration must fail for an invalid HWND or a conflicting owner. An unsuccessful registration or a stale removal must preserve the active procedure. The [Core lifetime test](../unit/tst_windowchrome.cpp) reattaches a backend to the same numeric handle to check invalidation of the previous attachment. Windows handle allocation remains outside the fixture's control.

## Callback lifetime

[`windows.lifetime`](./tst_win32lifetime.cpp) runs each case in a child process. After destruction of the test backend, its reserved storage has `PAGE_NOACCESS` protection to detect stale accesses.

- A synchronous `WM_WINDOWPOSCHANGING` callback during `MoveWindow` can destroy the chrome, recreate the window or replace settings. No subsequent move may use the old attachment. The latest settings must remain effective.
- An unrelated non-client leave must preserve the button press. Leaving the owner with a cached `Outside` hit must cancel it. A filtered client leave must leave a tracking request or a queued `WM_MOUSELEAVE`. These checks set the cached hit directly.
- Surface cases destroy the chrome or the host during native surface teardown and check reattachment after handle recreation.
- Menu cases cover caption and client right clicks, Alt+Space with thread-local keyboard state, mouse and keyboard commands, cancellation, selection of Close by mnemonic, icon double-click, keyboard navigation, nested requests, deletion, replacement and HWND recreation. A watchdog bounds the native loop. If the window and chrome survive, a second independent menu must open.

A menu can close before `WM_ENTERIDLE`. Lifetime cases post a private message at `WM_INITMENUPOPUP` to invoke the action once inside the loop. Early cancellation posts `WM_CANCELMODE` and requires zero idle actions. Only the keyboard and paint checks require an idle callback. The trace preserves owner, foreground and capture handles with timestamps after window deletion.

After `SC_KEYMENU` and the Up arrow, exactly one item must be highlighted. On Windows 11 the first idle frame captured with `QScreen::grabWindow()` must contain contrasting interior pixels. `PrintWindow()` can repaint a blank menu before capture and conceal the defect.

## Effects and frame

[`windows.effects`](./tst_win32effects.cpp) records DWM calls through a substitute backend. It checks backdrop replacement, legacy Blur, Acrylic and Mica activation and deactivation failures, retries after surface recreation, unavailable effects, margin failures, dark frame updates, corner preferences and restoration on detachment or recreation. With system borders, color changes reach DWM. Without system borders, a widget with a drawn border suppresses the DWM outline while a plain `QWindow` leaves it unchanged. Recorded calls cannot establish visual appearance.

[`windows.frame`](./tst_win32frame.cpp) compares client geometry across attachment cycles before and after exposure. Corner and topmost changes must preserve the HWND and client size. Pinning must preserve visibility and frame styles. Quick cases cover reentrant flag changes on Qt 6.10 or later and the example's alpha buffer during effect and chrome changes.

## Non-client input

[Windows input tests](./tst_win32input.cpp) run with `QT_SCALE_FACTOR` set to 1 and 1.5. Check the posted client message, signed coordinates, button transition, extended button identifier and return value for each supported input. Modifier and swapped-button tests use synthetic key states without changing desktop input settings.

A press followed by a release outside the button must produce no activation. A complete click must produce one handler call and one activation signal in Widgets and Quick. Replacing the Widgets chrome between press and release must cancel the press. Synthetic messages do not establish physical pointer behavior or Snap Layout visibility.

## Hit tests

[`windows.hittest`](./tst_win32hittest.cpp) sends `WM_NCHITTEST` to a child process window. Check caption, controls, content and resize edges with each axis independently constrained. Quick cases include item and ancestor transforms, shrinking, rotation, matrices and zero scale. System borders enabled and disabled select different resize paths.
