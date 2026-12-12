<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

<h1 align="center">
  <img src="./docs/images/qwindowkit.svg" alt="" width="120" height="108"><br>
  QWindowKit
</h1>

<p align="center">
  <strong>Custom title bars for Qt Widgets &amp; Qt Quick</strong><br>
  Native behavior on Windows, macOS and Linux
</p>

<p align="center">
  <a href="./docs/UserManual.md">Guide</a> ·
  <a href="./docs/Migration.md">Migration from 1.x</a> ·
  <a href="https://stdware.github.io/qwindowkit">API</a> ·
  <a href="./examples">Examples</a> ·
  <a href="./CHANGELOG.md">Changelog</a> ·
  <a href="./docs/README.zh-CN.md" lang="zh-CN" title="简体中文">中文</a>
</p>

QWindowKit adds application-defined title bars to Qt windows. Use the built-in title bar with a menu or tabs, or assign roles to controls in a custom layout. Window movement, resizing, system menus and visual effects depend on the active platform backend.

<table align="center">
  <tr>
    <td width="50%" align="center" valign="top">
      <a href="./docs/images/win11.png"><img src="./docs/images/win11.png" alt="QWindowKit on Windows 11" width="100%"></a><br>
      <strong>Windows 11</strong><br>
      Snap Layouts, Mica and Mica Alt
    </td>
    <td width="50%" align="center" valign="top">
      <a href="./docs/images/win10.png"><img src="./docs/images/win10.png" alt="QWindowKit on Windows 10" width="92%"></a><br>
      <strong>Windows 10</strong><br>
      Borders, shadows, acrylic and blur
    </td>
  </tr>
  <tr>
    <td width="50%" align="center" valign="top">
      <a href="./docs/images/mac.png"><img src="./docs/images/mac.png" alt="QWindowKit on macOS" width="100%"></a><br>
      <strong>macOS</strong><br>
      Native buttons, blur and Liquid Glass (macOS 26)
    </td>
    <td width="50%" align="center" valign="top">
      <a href="./docs/images/linux.png"><img src="./docs/images/linux.png" alt="QWindowKit on Linux" width="100%"></a><br>
      <strong>Linux</strong><br>
      X11 and Wayland window menus
    </td>
  </tr>
</table>

## Getting started

[Requirements](./docs/UserManual.md#requirements) · [Build and installation](./docs/UserManual.md#building-and-installing) · [Application integration](./docs/UserManual.md#integration-into-an-application)

| Application | Starting point | Example |
|---|---|---|
| Qt Widgets | [Attach `WidgetChrome` and embed a menu bar](./docs/UserManual.md#qt-widgets) | [Main window](./examples/mainwindow) |
| Qt Quick | [Import QWindowKit and use `TitleBar`](./docs/UserManual.md#qt-quick) | [QML application](./examples/qml) |
| Plain `QWindow` | [Define a hit test with `WindowChrome`](./docs/UserManual.md#hit-test-function) | [C++ reference](https://stdware.github.io/qwindowkit) |

The [CMake guide](./docs/UserManual.md#cmake) covers embedded sources and installed packages. Other entry points include [qmake](./QWindowKit.pro), [MSBuild](./QWindowKit.proj), [xmake](./xmake.lua) and [Meson](./meson.build). For distribution, see [CPack](./docs/UserManual.md#cpack-archives) and the [vcpkg overlay](./docs/UserManual.md#vcpkg-overlay).

## Community and development

[Development guide](./docs/Development.md) · [Test guide](./tests/README.md) · [Contribution rules](./AGENTS.md) · [Open checks](./docs/TODO.md)

[Discord](https://discord.gg/grrM4Tmesy) · Chinese QQ group `876419693`

## Acknowledgements

QWindowKit builds on the design and part of the code of [FramelessHelper](https://github.com/wangwenx190/framelesshelper) by wangwenx190. The original [MIT license](./LICENSES/FramelessHelper-MIT.txt) is included in this repository.

Thanks to [Maplespe](https://github.com/Maplespe) and [zhiyiYo](https://github.com/zhiyiYo).

## License

QWindowKit is licensed under the [Apache License 2.0](./LICENSE).
