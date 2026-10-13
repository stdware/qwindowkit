# Native Window Procedure Regressions

This Windows integration suite uses real QWidget HWNDs, the production Win32 window context, and independently installed predecessor and successor procedures. Each case runs in an isolated child process with an execution deadline of five seconds. The suite requires Widgets, Qt Test, and the native Windows QPA, and is not registered for the Qt fallback context. The suite requires no network, no input injection, no additional test framework, and no change of system settings.

Five chain cases check distinct predecessors and exact forwarding of messages and return values, restoration on detach, retention under later subclasses, reattachment without a procedure cycle, native destruction after detaching, removal from an active callback, and fresh registration after teardown. The assertions verify procedure identity, callback order, and teardown counts in addition to the absence of crashes. A fresh HWND does not guarantee that Windows reuses the same numeric handle.

Eight reentrancy cases compare non-client geometry and return values against non-nested calls on the same native windows. The cases cover the same and different windows, unmanaged windows and windows with an inactive hook, two nested levels, and deletion or replacement of the outer agent from an inner callback. A separate dispatcher probe submits the same HWND and message type with a different payload and requires the payload to remain unprocessed. Callback counts and nesting depth confirm that the intended paths ran. These cases are synchronous native-message tests, not native mouse or keyboard input tests.

```sh
cmake --build build --config Release --target tst_windowproc --parallel 4
ctest --test-dir build -C Release -R '^windows.windowproc$' --output-on-failure --no-tests=error
```

The runner checks the exact Qt Test pass count and rejects skips and expected failures. CTest limits the suite to 20 seconds, and the test process has an inner deadline of 15 seconds. The tests use the desktop resource lock shared with the other native regressions.

The implementation follows the documented per-window predecessor chain of [SetWindowLongPtrW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowlongptrw) and retires retained records at [WM_NCDESTROY](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-ncdestroy). The failure branches of installation and restoration and exact numeric HWND reuse are reviewed statically and are not injected in this suite.

Validation on the `safe-fixes` branch (2026-09-22): Windows 11, MSVC, Qt 6.12.0, Release, system borders enabled. All 13 cases of the native suite and all 22 CTest entries of that branch passed. Restoring the former global predecessor failed the distinct-window and detach assertions. Restoring the former message-context handling failed seven reentrancy cases on geometry or unwanted consumption. Other Qt, compiler, and Windows versions, sanitizers, and hosted CI were not run. The port to `main` has not been run on Windows.

## Native Menu and WinId Lifetime Regressions

`windows.windowlifetime` contains twenty-one cases, each in an isolated process. Eight menu cases use real HWNDs and native menu loops: cancellation, selection of Close, icon double-click, deletion of the agent or the window, recreation of the HWND, replacement of the agent, and a reentrant menu request. A fixed menu mnemonic drives the selection through posted character messages. These cases are native-message integration tests, not physical mouse or keyboard input tests. The callbacks must run, Close must reach the widget, and surviving registrations must service another menu.

Five WinId cases cover context deletion during actual surface teardown of the Windows QPA, nested surface notifications, native surface recreation, and deletion of QWindow or QWidget receivers during explicit event delivery. The receiver-deletion cases are controlled Qt event probes, not deletions from inside the destroy() stack of Qt. The QWindow delegate uses controlled non-lifecycle operations. The surface events, the WinId filter, the shared dispatcher, and the Win32 window context are production code.

The shared-library test compiles the unmodified private Win32 implementation, which is not exported, and injects a derived context through the existing factory. Static builds link that implementation from QWKCore. The derived context and the surface filter keep their allocations reserved after destruction and protect them with `VirtualProtect(PAGE_NOACCESS)`, therefore stale access fails deterministically. The test does not replace menu APIs and does not stub their return values. Hook cleanup and exact numeric HWND reuse also require static review, because fresh HWND allocation does not guarantee numeric reuse.

Seven attribute cases reach application callbacks through the synchronous `MoveWindow` and `WM_WINDOWPOSCHANGING` path of the production effect workaround. The cases delete the context, replace or remove the active key, change other supported keys, recreate the native window, and delete or replace the context during attribute replay. The tests verify callback reachability, return values, cached state, subsequent writes, and the restoration of the native geometry of a surviving unchanged window. Context deletion uses the same protected allocations as the menu cases. The cases use the real Win32 implementation and the Windows QPA with controlled non-lifecycle QWindow delegate operations, and do not cover visual effect correctness or physical input. The recreation callback consumes the old native message, therefore Qt does not continue to dispatch the message to the QPA window that the callback destroyed. An eighth attribute case deletes the context during `WM_STYLECHANGING` in the native window initialization, before the replay starts, and the obsolete initialization must stop.

The runner requires 23 passes, which are 21 cases plus initialization and cleanup, rejects skips and expected failures, and shares the inner bound of 15 seconds, the CTest bound of 20 seconds, and the desktop lock with `windows.windowproc`. Native menu loops have a watchdog of 1.5 seconds, and failure to enter the intended callback remains a test failure.

```sh
cmake --build build --config Release --target tst_windowlifetime --parallel 4
ctest --test-dir build -C Release -R '^windows.windowlifetime$' --output-on-failure --no-tests=error
```
