<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Resize cursor tests

[Execution prerequisites](../README.md#selection) · [Registration](./CMakeLists.txt)

The fixture selects `QtBackend` through `BackendOverride` for each enabled UI module. `fallbackcursor.offscreen` uses the offscreen plugin. `fallbackcursor.windows` additionally exercises native handle destruction and recreation on Windows. Both use synchronous Qt events. Physical pointer input and cursor pixels are outside their scope.

## Restoration criteria

- The first saved cursor must survive temporary application writes until resize ownership ends. Compare standard shapes, color pixmaps with hotspots and monochrome bitmaps.
- Moving into the client area, releasing, leaving, hiding, changing window state, recreating a handle and destroying the chrome must restore the saved cursor on a surviving host.
- Quick constraint signals trigger immediate restoration. Widget constraint and fixed-size flag changes require another mouse event if Qt emits no constraint signal.
- Repeated ownership must preserve the original cursor. No restoration may target a destroyed host. For Widgets, deletion of the chrome during either cursor-change notification must be safe.

```sh
cmake --build build --config Release --target tst_fallbackcursor
ctest --test-dir build -C Release -R '^fallbackcursor[.]' --output-on-failure --no-tests=error
```
