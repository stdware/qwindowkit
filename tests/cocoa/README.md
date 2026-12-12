<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Cocoa integration tests

[Execution prerequisites](../README.md#selection) · [Registration](./CMakeLists.txt)

These tests require a macOS desktop, the Cocoa platform plugin, Widgets and `QWINDOWKIT_FORCE_QT_BACKEND=OFF`. Close competing test sessions to avoid focus changes. AppKit and Objective-C runtime queries inspect native state. Quick adds cases to the chrome, button and double-click suites.

| Suite | Assertions |
|---|---|
| `cocoa.chrome` | Full-size content, title visibility, transparency and safe-area layout survive a style change. Disabling or destroying the chrome restores the frame. Coverage includes late attachment, native window recreation and Quick flag changes. |
| `cocoa.buttons` | Native buttons follow visibility requests and changes to the selected `NativeButtonArea`. Removing the last area restores native positions. |
| `cocoa.effects` | Effect views, tint, radius, background and content layer follow changes, removal and recreation. Liquid Glass requires macOS 26 or later. An unsupported request must remain inactive. |
| `cocoa.hooks` | The first proxy replaces `mouseDownCanMoveWindow` once. The final proxy restores it. Unmanaged views retain the original behavior. The tested `NSWindow` methods remain unchanged. |
| `cocoa.doubleclick` | Qt mouse events exercise caption roles, window flags, constraints and state transitions. |

```sh
ctest --test-dir build -C Release -R '^cocoa[.]' --output-on-failure --no-tests=error
```

Physical input, full screen transitions and system preferences require [double-click acceptance](../manual/cocoa-doubleclick.md) and [window lifecycle acceptance](../manual/cocoa-hooks.md). Native state checks do not establish visual appearance.
