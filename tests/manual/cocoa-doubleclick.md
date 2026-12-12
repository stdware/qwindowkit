<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Cocoa title bar double-click acceptance

[Caption behavior](../../docs/UserManual.md#double-click-on-the-caption) · [Automated coverage](../cocoa/README.md)

## Environment

Use the [Cocoa desktop configuration](./cocoa-hooks.md#environment). Perform each check with a physical pointing device on both a Widgets and a Quick window. Use an inert interactive child for the control case. Record Qt window state, effective flags and visible geometry before and after each action.

## Input matrix

Unless a row specifies another condition, use a resizable window outside full screen and a left double-click without a drag on a visible, enabled `Caption` region away from native buttons. Read back the flags after every change and show the window again if Qt hides it.

| Condition | Initial state | Expected result |
|---|---|---|
| `WindowMaximizeButtonHint` present | Normal or maximized | Maximize or restore, respectively |
| No decoration hints | Normal or maximized | Maximize or restore, respectively |
| Maximize hint absent with other decoration hints present | Normal or maximized | No toggle |
| Full screen | Full screen | No toggle |
| Equal minimum and maximum sizes on both axes | Normal | No toggle |
| Middle or right button | Normal or maximized | No toggle. Dismiss any system menu separately. |
| Client area or interactive child | Normal or maximized | No toggle |
| Hidden, disabled or unmarked title bar with no inherited caption role | Normal or maximized | No toggle |

Repeat the eligible cases after changing the maximize hint, hiding and showing the window, and recreating its native handle. Two successive toggles must restore the initial state and preserve unrelated state bits. Repeat for each available [macOS title bar preference](https://support.apple.com/en-nz/guide/mac-help/mchlp1119/mac). The custom caption follows the same matrix for each preference. Apply the [transition and cleanup criteria](./cocoa-hooks.md#acceptance-criteria).
