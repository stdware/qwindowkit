<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Linux desktop tests

[Execution prerequisites](../README.md#selection) · [Registration](../unit/CMakeLists.txt) · [Display setup](./run.sh)

Enable `QWINDOWKIT_TEST_LINUX_DESKTOP` on Linux with `QWINDOWKIT_FORCE_QT_BACKEND=OFF`. Install Bash, GNU timeout, Xvfb, xprop, Openbox, Weston with the headless backend and Pixman renderer, and Qt's xcb and Wayland platform plugins.

```sh
cmake --build build --config Release --target tst_desktop
ctest --test-dir build -C Release -R '^desktop[.]linux$' --output-on-failure --no-tests=error
```

The [desktop fixture](../unit/tst_desktop.cpp) runs on private X11 and Wayland displays with `QT_SCALE_FACTOR` set to `1` and `1.5`. It checks backend selection, window flags, role mapping, cursor restoration, independent window attachments, settings across disable and enable cycles, and native window recreation. A system menu request without a physical press covers the request path only. Menu placement, compositor input serials and pointer grabs require real input.
