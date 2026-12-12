<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Cocoa window lifecycle acceptance

[Automated coverage](../cocoa/README.md) · [Double-click matrix](./cocoa-doubleclick.md)

## Environment

Use a macOS desktop with the Cocoa backend enabled, both UI modules and a matching Qt kit. Record the macOS, SDK, compiler and Qt versions. Create a managed Widgets window, a managed Quick window and an unmanaged control window in one process. Record the initial method implementations on the Qt view class and `NSWindow` before attaching the first backend.

## Acceptance criteria

| Operation | Expected result |
|---|---|
| Attach the first and second managed windows. | Only the first attachment changes `mouseDownCanMoveWindow` on the Qt view class. `NSWindow` implementations of `setStyleMask:`, `setTitlebarAppearsTransparent:`, `sendEvent:`, `canBecomeKeyWindow` and `canBecomeMainWindow` remain unchanged. |
| Drag the caption, click a translucent content area, type text and activate a button. | Only the caption drag moves the managed window. Each input reaches the intended control once. The unmanaged window retains its original behavior. |
| Toggle native button visibility and change the button area. Enter and leave full screen. | Visible native buttons follow the selected area and retain their actions. After exit, the native title remains hidden, the title bar is transparent and content extends underneath it. |
| Hide, show and recreate the native window. Destroy a managed window immediately after showing it and process pending events. | No callback accesses a destroyed object. Surviving windows receive each notification once. |
| Destroy the managed windows in both creation orders and attach a new window. | The hook remains active until the last proxy is released. The original implementation returns after release. The next attachment installs a single replacement. |

Allow up to five seconds for each transition. Record a timeout as a failure and an unavailable environment as missing coverage. Close all windows between scenarios.
