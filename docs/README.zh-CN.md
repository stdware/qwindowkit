<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

<h1 align="center">
  <img src="./images/qwindowkit.svg" alt="" width="120" height="108"><br>
  QWindowKit
</h1>

<p align="center">
  <strong>为 Qt Widgets 和 Qt Quick 定制窗口标题栏</strong><br>
  保留 Windows、macOS 和 Linux 的原生窗口交互
</p>

<p align="center">
  <a href="./UserManual.zh-CN.md">手册</a> ·
  <a href="./Migration.zh-CN.md">从 1.x 迁移</a> ·
  <a href="https://stdware.github.io/qwindowkit">API</a> ·
  <a href="../examples">示例</a> ·
  <a href="./CHANGELOG.zh-CN.md">更新日志</a> ·
  <a href="../README.md" lang="en">English</a>
</p>

QWindowKit 为 Qt 窗口提供由应用绘制的标题栏。可在内置标题栏中加入菜单或标签页，也可为自定义布局中的控件指定角色。窗口移动、调整大小、系统菜单和视觉特效的支持范围取决于当前平台后端。

<table align="center">
  <tr>
    <td width="50%" align="center" valign="top">
      <a href="./images/win11.png"><img src="./images/win11.png" alt="Windows 11 上的 QWindowKit 窗口" width="100%"></a><br>
      <strong>Windows 11</strong><br>
      贴靠布局、Mica 和 Mica Alt
    </td>
    <td width="50%" align="center" valign="top">
      <a href="./images/win10.png"><img src="./images/win10.png" alt="Windows 10 上的 QWindowKit 窗口" width="92%"></a><br>
      <strong>Windows 10</strong><br>
      系统边框、阴影、亚克力和模糊效果
    </td>
  </tr>
  <tr>
    <td width="50%" align="center" valign="top">
      <a href="./images/mac.png"><img src="./images/mac.png" alt="macOS 上的 QWindowKit 窗口" width="100%"></a><br>
      <strong>macOS</strong><br>
      原生按钮、模糊效果和 Liquid Glass（macOS 26）
    </td>
    <td width="50%" align="center" valign="top">
      <a href="./images/linux.png"><img src="./images/linux.png" alt="Linux 上的 QWindowKit 窗口" width="100%"></a><br>
      <strong>Linux</strong><br>
      X11 和 Wayland 系统菜单
    </td>
  </tr>
</table>

## 快速开始

[环境要求](./UserManual.zh-CN.md#环境要求) · [构建与安装](./UserManual.zh-CN.md#构建与安装) · [应用集成](./UserManual.zh-CN.md#在应用程序中集成)

| 应用类型 | 使用指南 | 示例 |
|---|---|---|
| Qt Widgets | [附着 `WidgetChrome` 并嵌入菜单栏](./UserManual.zh-CN.md#qt-widgets) | [主窗口](../examples/mainwindow) |
| Qt Quick | [导入 QWindowKit 并使用 `TitleBar`](./UserManual.zh-CN.md#qt-quick) | [QML 应用](../examples/qml) |
| 普通 `QWindow` | [通过 `WindowChrome` 定义命中测试](./UserManual.zh-CN.md#命中测试函数) | [C++ 参考](https://stdware.github.io/qwindowkit) |

[CMake 指南](./UserManual.zh-CN.md#cmake)介绍嵌入源码和使用安装包两种方式。其他构建入口包括 [qmake](../QWindowKit.pro)、[MSBuild](../QWindowKit.proj)、[xmake](../xmake.lua) 和 [Meson](../meson.build)。分发方式见 [CPack](./UserManual.zh-CN.md#cpack-归档) 和 [vcpkg overlay](./UserManual.zh-CN.md#vcpkg-overlay)。

## 社区与开发

[开发指南](./Development.zh-CN.md) · [测试指南](../tests/README.md) · [协作约定](./AGENTS.zh-CN.md) · [待验证事项](./TODO.md)

[Discord](https://discord.gg/grrM4Tmesy) · QQ 交流群 `876419693`

## 致谢

QWindowKit 延续了 wangwenx190 的 [FramelessHelper](https://github.com/wangwenx190/framelesshelper) 的设计，并沿用部分代码。仓库中保留了原项目的 [MIT 许可证](../LICENSES/FramelessHelper-MIT.txt)。

感谢 [Maplespe](https://github.com/Maplespe) 和 [zhiyiYo](https://github.com/zhiyiYo)。

## 许可证

QWindowKit 采用 [Apache License 2.0](../LICENSE) 许可证。
