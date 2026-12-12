<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Widgets border lifetime tests

[Execution prerequisites](../README.md#selection) · [Registration](./CMakeLists.txt)

`widgetborder.lifetime` requires Windows and Widgets. The offscreen fixture selects the production Windows 10 border handler through a substitute backend on every supported Windows version. The backend records calls to `drawWindows10BorderNative()`. This isolates event delivery from automatic backend selection and GDI or DWM rendering.

Each case runs in a child process. The cases cover `UpdateRequest`, `Expose`, consuming filters, nested destruction and deletion of the chrome or window during event delivery. Normal delivery must produce one draw. Destruction must suppress the final draw and further shared filters. A surviving receiver must still receive its event after destruction of the chrome.

```sh
cmake --build build --config Release --target tst_widgetborder
ctest --test-dir build -C Release -R '^widgetborder[.]lifetime$' --output-on-failure --no-tests=error
```

[Dispatcher lifetime cases](../unit/tst_dispatchlifetime.cpp) cover nested callbacks and immediate address reuse independently of the Windows border handler.
