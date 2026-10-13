# Cocoa Hook Cleanup Acceptance

## Static Review

The double-click change in the same commit establishes the custom title bar policy. Its native acceptance is described separately in [cocoa-doubleclick.md](cocoa-doubleclick.md).

- `NSWindowProxy::sendEvent` only forwarded to the saved IMP. Its event capture and event-loop processing were inside `#if 0`. The wrapper is removed together with its installation, restoration, saved IMP and type, and the disabled event-capture remnants.
- The installation and restoration of `canBecomeKeyWindow` and `canBecomeMainWindow` were inside `#if 0`, with no other caller. The disabled blocks, the functions, and the saved IMPs and types are removed together.
- `mac_getNSWindow` had no caller. The proxy obtains the NSWindow from its NSView directly. The unused helper local to the translation unit is removed.
- `m_cursorShapeChanged` of the Cocoa event filter was only declared and initialized. Both are removed. The active member of the same name in the Qt fallback context remains untouched.

These C++ helpers are defined only in `cocoawindowcontext.mm`, have no export annotation or Q_OBJECT metadata, and are not declared in installed headers. The declaration and the virtual interface of `CocoaWindowContext` are unchanged. The project uses hidden visibility for C++ symbols and inline functions. Source inspection found no consumer of a public ABI. This conclusion is not based on a comparison of Mach-O symbols before and after the change.

The remaining hook pairs are:

| Target | Installed callback | Saved implementation restored |
| --- | --- | --- |
| NSWindow `setStyleMask:` | `setStyleMask` | `oldSetStyleMask` |
| NSWindow `setTitlebarAppearsTransparent:` | `setTitlebarAppearsTransparent` | `oldSetTitlebarAppearsTransparent` |
| Native view `mouseDownCanMoveWindow` | `mouseDownCanMoveWindow` | `oldMouseDownCanMoveWindow` |

Their callback bodies, their order, the view class selection, and the observer ownership remain unchanged. The hooks are still installed when the proxy registry is empty, and removing the final proxy still restores the hooks and releases the window observer. The proxy lifetime token and the asynchronous native button work remain unchanged. QWindowKit no longer replaces or restores NSWindow `sendEvent:`.

## Required Native Acceptance

Status: pending. Builds and tests on other platforms do not compile this Objective-C++ file and cannot establish the correctness of the Cocoa hooks. The change adds no macOS UI job and no test with a substitute runtime for this deletion.

On a local macOS desktop, Core, Widgets, and Quick are built with supported Qt 5 and Qt 6 configurations with the Cocoa context enabled. The report records the exact macOS, SDK, compiler, and Qt versions and compares the exported symbols before and after the cleanup. The following steps run with real Widgets and Quick windows, including both kinds alive at the same time:

1. Before any agent is created, the IMPs of the three remaining selectors and of NSWindow `sendEvent:` are recorded. After the first managed window is created, only the three retained selectors may change. Adding another window must not replace them again. The actual view classes are recorded as well.
2. Mouse and keyboard input is delivered to managed and unmanaged windows. Title dragging, focus activation, text input, and ordinary button clicks are checked, each action must be delivered once, and unmanaged windows must behave normally.
3. The window enters and exits fullscreen, and the traffic-light close, minimize, and zoom actions, the native button placement and visibility, and the [double-click matrix](cocoa-doubleclick.md) are exercised. Custom title bars must stay transparent, and the content must remain extended under them.
4. Windows and agents are destroyed both in creation order and in reverse order. While one managed window remains alive, its hooks and input must continue to work. After the last one is destroyed, all retained IMPs must equal their original values, and `sendEvent:` must never have changed. Repeated creation and destruction checks the reinstallation.
5. The steps cover hide and show, native handle recreation, and immediate destruction after show with queued native button work. Pending events are processed after teardown, and the run checks for crashes, stale callbacks, and duplicate observer notifications.

Each transition wait is bounded, for example to five seconds, all windows are cleaned up between runs, and every failed or unavailable case is recorded. A missing macOS desktop or SDK is missing coverage, not a pass. The acceptance remains open until the native build, symbol, and behavior checks are complete.
