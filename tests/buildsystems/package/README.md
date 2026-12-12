<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Installed CMake package tests

[Execution prerequisites](../../README.md#selection) · [Consumer interface](../../../docs/UserManual.md#cmake) · [Test registration](./Tests.cmake)

The installation fixture stages the enabled modules in the build tree. Use `QWINDOWKIT_INSTALL=ON`. Component checks require a discoverable Qt prefix. Each component case configures an independent consumer against the staged package, including installations with a custom library directory.

| Test or component case | Acceptance criterion |
|---|---|
| `buildsystems.publicheaders` | All enabled public headers are present. Private headers and private include directories are absent. |
| [`buildsystems.cmake`](../cmake/Tests.cmake) | The consumer compiles and links with the installed targets. QWindowKit private headers remain inaccessible. |
| `present`, `default`, `core` | Explicit, implicit and Core-only selections expose the expected components. The consumer links the selected targets. |
| `missing-required`, `unknown-required` | Configuration fails with a package diagnostic identifying the missing and available components. A timeout does not satisfy this check. |
| `optional`, `optional-qt-missing` | The unavailable component has a false found flag. Usable required components remain available. |
| `quiet-missing`, `repeat` | A quiet lookup reports failure without a fatal error. A subsequent valid lookup succeeds. |

The component case prefix is `buildsystems.components.`. Separate Core-only, Widgets-only, Quick-only and combined builds distinguish genuinely absent modules from unknown names. Both UI selections include Core. The consumers check discovery, compilation and linkage. Runtime registration is covered by the [installed QML test](../../qmltypes/CMakeLists.txt).

```sh
ctest --test-dir build -C Release -R '^buildsystems[.](publicheaders$|components[.]|cmake$)' --output-on-failure --no-tests=error
```
