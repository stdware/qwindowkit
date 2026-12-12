<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Test selection and execution

[Build options](../docs/UserManual.md#cmake-build-options) · [Test design](../docs/Development.md#tests) · [Open checks](../docs/TODO.md)

## Selection

Configure with `QWINDOWKIT_BUILD_TESTS=ON` and the modules under test. Qt Test must be available for the selected Qt installation. Use a compiler environment compatible with that installation. The commands below assume a Release build tree named `build`. Use the configured build type for single-configuration generators.

```sh
ctest --test-dir build -C Release -N
cmake --build build --config Release --target qwk_fast_unit_tests
ctest --test-dir build -C Release -L '^fast$' --output-on-failure --no-tests=error
```

The `fast` label selects offscreen tests, including a component test. For a single test, build its executable and use `-R` with an anchored test name. For installation fixtures, build all installable targets first with `cmake --build build --config Release`. CTest runs fixture dependencies automatically. Verify registration against the applicable [conditions](./CMakeLists.txt) and the suite's CMake file. An empty selection provides no coverage.

| Selection | Scope and prerequisites |
|---|---|
| [Unit and component tests](./unit/CMakeLists.txt) | Core and enabled UI modules. The closed-drawer case requires Qt Quick Controls and its QML imports. `desktop.offscreen` checks the Qt backend independently of the fast group. |
| [CMake consumers](./buildsystems/package/README.md) · [qmake consumers](./buildsystems/qmake/README.md) · [MSBuild consumer](./buildsystems/msbuild/Tests.cmake) | Staged installation, matching Qt and the selected build tools |
| [QML tooling](./qmltypes/CMakeLists.txt) · [Designer](./designer/CMakeLists.txt) | Installed Quick module or enabled Designer plugin, respectively |
| [Fallback cursor](./fallbackcursor/README.md) | Widgets, Quick or both |
| [Windows](./windows/README.md) · [Cocoa](./cocoa/README.md) | Native desktop, Widgets and the corresponding native backend |
| [Widgets border](./widgetborder/README.md) · [Quick border](./quickborder/CMakeLists.txt) | Windows with the corresponding UI module |
| [Linux desktop](./linux/README.md) | X11 and Wayland integration with private display servers |
| [Cocoa input](./manual/cocoa-doubleclick.md) · [Cocoa window lifecycle](./manual/cocoa-hooks.md) | Manual acceptance on a macOS desktop |

## Qt Test results

The [registration function](./TestTargets.cmake) defines the time budget, environment, labels and optional desktop lock. The [runner](./RunQtTest.cmake) writes `<test>-<configuration>.txt` and `.xml` in the suite's build directory. A timeout or a nonzero exit code fails the test. With `PASSES`, the XML report must contain the specified number of passes, including initialization and cleanup, with no skips or expected failures.

A CTest resource lock serializes desktop tests within one run. Windows desktop tests also share a file lock under `TEMP` across runs. Keep unrelated foreground applications and concurrent desktop sessions from changing focus during input checks. A successful automated check covers only its asserted behavior.

## Diagnostic policy

The [diagnostic expressions](./diagnostics.json) apply to lowercased output. A match fails a Qt Test run, a consumer build step or a CI command. Only a complete MSBuild summary line is exempt. The [local checker](./Diagnostics.cmake) inspects captured output. The [CI runner](../.github/scripts/run_strict.py) processes the output line by line and emits annotations. The [policy test](./CheckDiagnostics.cmake) covers Qt Test diagnostics, case differences and summary boundaries.

## Independent Windows consumers

[installed.py](./buildsystems/installed.py) copies an existing prefix to a path containing spaces, builds a separate application and checks QML registration and, with Widgets, host resolution. Use Python 3.11 or later, a matching Qt on `PATH` and the consumer toolchain. Set `QTDIR` for MSBuild and xmake.

```sh
python tests/buildsystems/installed.py qmake /path/to/prefix --quick-only
python tests/buildsystems/installed.py msbuild /path/to/prefix --config Debug
```

The supported entry points are `qmake`, `msbuild`, `xmake` and `meson`. The default selection requires Widgets and Quick in Release. Use `--data` for a nonstandard relative data directory.

## CI coverage

The [CI workflow](../.github/workflows/ci.yml) and its [scripts](../.github/scripts/) define the toolchains, required registrations and artifact validation. The [vcpkg workflow](../.github/workflows/vcpkg.yml) uses the [consumer manifest](./buildsystems/vcpkg/vcpkg.json) and requires manual dispatch. Local CTest results do not establish a workflow result.
