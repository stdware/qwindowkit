<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Installed qmake modules

[Execution prerequisites](../../README.md#selection) · [Consumer interface](../../../docs/UserManual.md#qmake) · [Registration](./Tests.cmake)

These tests consume a CMake installation through qmake. They require installation rules, a working qmake and a compatible make program. `buildsystems.qmake` resolves the module descriptors through `QMAKEPATH` and links a consumer that references each selected module's meta-object.

## Reconfiguration

With both UI modules enabled, the [reconfiguration fixture](./Reconfigure.cmake) retains one library build tree across the following stages. CTest fixture dependencies enforce order. A resource lock prevents concurrent modification.

| Stage | Required state |
|---|---|
| `prepare` | A clean, isolated build directory with both UI modules enabled and examples and tests disabled |
| `build_core`, `build_widgets`, `build_quick` | The respective library targets in dependency order |
| `all` | Core, Widgets and Quick |
| `core` | Core alone, with the disabled modules' old descriptors still present in the build tree |
| `widgets` | Core and Widgets |
| `quick` | Core and Quick. The consumer imports QWindowKit and instantiates a title bar without a direct C++ module reference. |
| `restored` | Core, Widgets and Quick |

Each module selection uses a fresh installation prefix and consumer directory with custom installation paths. The installed descriptors and library artifacts must match the enabled modules exactly. Clearing the library build tree would conceal stale output. Cleanup of an existing user installation is outside the test scope.

```sh
ctest --test-dir build -C Release -R '^buildsystems[.]qmake$' --output-on-failure --no-tests=error
ctest --test-dir build -C Release -L '^reconfigure$' --output-on-failure --no-tests=error
```
