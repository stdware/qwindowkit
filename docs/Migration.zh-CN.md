<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# QWindowKit 从 1.x 到 2.0 的迁移指南

**语言：** [English](./Migration.md) | 简体中文

使用 1.x 窗口代理的应用和插件需要修改源码并重新构建。本文以 [1.5.0 正式版](https://github.com/stdware/qwindowkit/tree/1.5.0) 为示例基线。[1.x 开发快照](https://github.com/stdware/qwindowkit/tree/3a5e279205f3479cd16fe1f8e3214615aec5e514)还提供了 `no-system-menu`、`dwm-border-color`、玻璃特效设置和 `QWindowKit_QT_VERSION_MAJOR`。从 1.5.0 迁移时可跳过这些条目。

1.x 应用通常将按钮单击信号连接到窗口操作。2.0 指定角色后，鼠标单击即可触发该角色的默认动作。如果保留原有的最大化处理函数，单击一次可能使窗口最大化后立即还原。

| 应用类型 | 迁移路径 |
|---|---|
| 使用自定义标题栏的 Widgets 应用 | 保留布局，为控件指定角色。详见 [Qt Widgets](#migration-widgets-zh)。 |
| QML 应用或承载 Quick 内容的 C++ 窗口 | 改用 2.0 模块和附加属性，移除旧代理的注册与初始化。详见 [Qt Quick](#migration-quick-zh)。 |
| 直接使用 `QWindow` 或自行绘制标题栏的应用 | 使用 `WindowChrome::of()` 和命中测试函数。详见[角色与命中测试](#migration-roles-zh)。 |

当前环境要求、平台限制和 QML 契约见[用户手册](./UserManual.zh-CN.md)。各个类和函数的契约见 [C++ API 参考](https://stdware.github.io/qwindowkit)。

## 构建与部署

1. 记录同一进程内各应用和插件的 Qt 套件、启用模块、链接方式和构建配置。在源码、Qt Designer 窗体、QML 导入和构建脚本中查找 `WindowAgent`、`StyleAgent`、`setWindowAttribute`、`registerTypes`、`QWindowKit 1.0` 和 `QWINDOWKIT_`。对于自动生成的窗体，修改原始 `.ui` 文件。
2. 按[环境要求](./UserManual.zh-CN.md#环境要求)选择工具链。为 2.0 使用独立的构建目录和安装前缀。
3. 清除过期的 `QWindowKit_DIR` 以及指向 1.x 的头文件、库和 QML 导入路径。使用同一套 Qt 和 QWindowKit 安装文件重新配置并构建应用及插件。

### CMake

按[已安装的包](./UserManual.zh-CN.md#已安装的包)中的示例替换 1.x 的包查找和链接命令。编译下文的 Widgets 示例时，仅将 `main.cpp` 加入可执行目标。其他应用按[模块表](./UserManual.zh-CN.md#模块)选择组件和目标。

| 1.x 配置 | 2.0 调整 |
|---|---|
| Qt 5 与 Qt 6 选择逻辑、`QWindowKit_QT_VERSION_MAJOR` | 直接选择 Qt 6。移除依赖该包变量的分支。 |
| `QWINDOWKIT_FORCE_QT_WINDOW_CONTEXT` | 改为 `QWINDOWKIT_FORCE_QT_BACKEND`。在 C++ 中引入 `<QWKCore/qwkconfig.h>` 和 `<QWKCore/qwkglobal.h>`，用 `QWINDOWKIT_CONFIG(FORCE_QT_BACKEND)` 判断构建设置。 |
| `QWINDOWKIT_ENABLE_STYLE_AGENT` | 移除该选项和相应预处理检查，改用 Qt 主题通知。 |
| `QWINDOWKIT_BUILD_WIDGETS`、`QWINDOWKIT_BUILD_QUICK`、`QWINDOWKIT_BUILD_STATIC`、`QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS` | 保留所需设置。使用 QML 时，在源码构建中显式启用 Quick。 |
| 为 QWindowKit 单独引入的 qmsetup 依赖 | 如果项目其他部分未使用该依赖，则移除该依赖。嵌入源码树时，在 `add_subdirectory()` 之前设置模块选项。 |

### qmake 与 MSBuild

- 移除手动引入的 `QWKCore.pri`、`QWKWidgets.pri` 和 `QWKQuick.pri`。按 [qmake 集成说明](./UserManual.zh-CN.md#qmake)选择模块并重新生成 Makefile。
- 按 [MSBuild 集成说明](./UserManual.zh-CN.md#visual-studio-与-msbuild)替换旧属性表。核对配置和平台后，移除重复的手工链接项。

<a name="migration-widgets-zh"></a>

## Qt Widgets

### 现有标题栏

以下 1.5.0 代码片段位于窗口构造函数中，执行前已创建标题栏、搜索框和关闭按钮。关闭操作由应用提供。

```cpp
auto agent = new QWK::WidgetWindowAgent(this);
agent->setup(this);
agent->setTitleBar(titleBar);
agent->setHitTestVisible(searchEdit);
agent->setSystemButton(QWK::WindowAgentBase::Close, closeButton);
connect(closeButton, &QPushButton::clicked, this, &QWidget::close);
```

在 2.0 中，将 `<QWKWidgets/widgetwindowagent.h>` 替换为 `<QWKWidgets/widgetchrome.h>`。在显示窗口之前调用 `of()`，创建控件后指定角色，并移除到 `close()` 的连接。

```cpp
using QWK::WidgetChrome;
using QWK::WindowChrome;

WidgetChrome::of(this);
WidgetChrome::setRole(titleBar, WindowChrome::Caption);
WidgetChrome::setRole(searchEdit, WindowChrome::Interactive);
WidgetChrome::setRole(closeButton, WindowChrome::Close);
```

标题区域的子控件可能继承拖动行为。为需要接收普通输入的编辑框、菜单和应用按钮指定 `Interactive`。具有应用专用动作的按钮可使用 `Interactive` 并保留原有单击连接。

### 内置标题栏

如果原标题栏只含菜单、标题和标准按钮，可用 `QWK::TitleBar` 替换自定义布局。在 `QMainWindow` 中，先将现有菜单栏交给标题栏，再调用 `QMainWindow::setMenuWidget()`。否则主窗口可能在替换时删除原菜单栏。

`main.cpp`

```cpp
#include <QtWidgets/QApplication>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QWKWidgets/titlebar.h>
#include <QWKWidgets/widgetchrome.h>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QMainWindow window;
    window.setWindowTitle(QStringLiteral("Example"));
    QWK::WidgetChrome::of(&window);

    auto bar = new QWK::TitleBar(&window);
    auto file = window.menuBar()->addMenu(QStringLiteral("File"));
    file->addAction(QStringLiteral("Quit"), &window, &QWidget::close);
    bar->setMenuWidget(window.menuBar());
    window.setMenuWidget(bar);

    window.resize(800, 500);
    window.show();
    return app.exec();
}
```

### Qt Designer

在相关控件上设置动态属性 `qwkChromeRole`。使用角色名称并禁用翻译。宿主窗口仍需调用 `WidgetChrome::of()`。如果窗体中存在名为 `qwkTitleBar`、`qwkSystemButton`、`qwkHitTestVisible` 或 `qwkSystemButtonArea` 的自定义属性，按顺序分别使用 `Caption`、对应的系统按钮角色、`Interactive` 或 `NativeButtonArea`。转换后移除原属性。

```xml
<property name="qwkChromeRole" stdset="0">
    <string notr="true">Caption</string>
</property>
```

<a name="migration-quick-zh"></a>

## Qt Quick

### 模块注册与导入

1. 在所有 QML 文档中将 `import QWindowKit 1.0` 替换为 `import QWindowKit` 或 `import QWindowKit 2.0`，包括可复用组件。重新构建 QML 缓存和资源。
2. 使用随包提供的构建集成时，链接 Quick 模块并移除 `QWK::registerTypes(&engine)`。手工链接时，引入 `<QWKQuick/qwkquickglobal.h>`，在首次导入前调用 `QWK::registerQmlTypes()`。手工链接静态库时还须保留资源初始化目标文件。
3. 在 `qt6_add_qml_module()` 中将 `QWindowKit_QML_IMPORT_PATH` 传给 `IMPORT_PATH`，供 QML 工具使用。单独检查时使用 `qmllint -I <prefix>/qml Main.qml`。安装内容中没有独立的运行时 QML 插件，仅设置导入路径无法注册 C++ 类型。

### QML 窗口

以下 1.5.0 示例使用 `WindowAgent`，在对象创建后注册各个项。

```qml
import QtQuick
import QtQuick.Controls
import QWindowKit 1.0

Window {
    id: root
    width: 800
    height: 500

    WindowAgent { id: agent }

    Item {
        id: bar
        width: parent.width
        height: 36
        Button {
            id: closeButton
            anchors.right: parent.right
            text: qsTr("Close")
            onClicked: root.close()
        }
    }

    Component.onCompleted: {
        agent.setup(root)
        agent.setTitleBar(bar)
        agent.setSystemButton(WindowAgent.Close, closeButton)
        root.show()
    }
}
```

在 2.0 中移除 `WindowAgent` 对象和初始化代码块。在窗口和项上使用附加类型 `WindowChrome`。内置 `TitleBar` 提供标题区域和系统按钮，并在 macOS 上预留原生按钮区域。以下 `Main.qml` 还加入了搜索框。

```qml
import QtQuick
import QtQuick.Controls
import QWindowKit

Window {
    width: 800
    height: 500
    visible: true
    title: qsTr("Example")

    TitleBar {
        width: parent.width
        TextField {
            width: 180
            placeholderText: qsTr("Search")
            WindowChrome.role: WindowChrome.Interactive
        }
    }
}
```

如果需要保留自定义布局，可用以下项替换 `TitleBar` 代码块。此方案在各平台使用自定义关闭按钮。如果应用还要替换 macOS 原生按钮，在外层 `Window` 上设置 `WindowChrome.nativeButtonsVisible: false`。

```qml
Item {
    width: parent.width
    height: 36
    WindowChrome.role: WindowChrome.Caption

    TextField {
        width: 180
        placeholderText: qsTr("Search")
        WindowChrome.role: WindowChrome.Interactive
    }

    WindowButton {
        anchors.right: parent.right
        height: parent.height
        role: WindowChrome.Close
    }
}
```

`WindowButton` 使用自身的 `role` 属性，普通项使用 `WindowChrome.role`。删除带有 `Close` 角色的控件上原有的 `onClicked: root.close()`。如果项目已使用自定义的 `WindowAgent` 附加属性，按各属性的用途分别替换。上方 1.5.0 示例使用的是代理方法。

### C++ 与可复用项

将 `<QWKQuick/quickwindowagent.h>` 替换为 `<QWKQuick/quickchrome.h>`。对于 `QQuickWindow *window` 和 `QQuickItem *bar`，使用 `QWK::QuickChrome::of(window)` 和 `QWK::QuickChrome::setRole(bar, QWK::WindowChrome::Caption)`。带有角色的项加入窗口时也可创建窗口外框。

将窗口级设置和处理函数放在窗口上。尚未加入窗口的项可以暂存写入。如果项移动到其他窗口，已应用的设置仍留在原窗口，只有尚未应用的写入随项移动。调用 `activateButton()` 等动作需要已有的窗口外框。

<a name="migration-roles-zh"></a>

## 角色与命中测试

在共用代码中，将 `<QWKCore/windowagentbase.h>` 替换为 `<QWKCore/windowchrome.h>`。每个宿主最多拥有一个窗口外框。重复调用 `of()` 返回已有对象。仅查询时使用 `find()`。如果创建期间的回调可能销毁对象，须检查返回值是否为空。移除代理的单独销毁逻辑和原生句柄重建后的重复初始化。调用 `setEnabled(false)` 可暂时恢复系统边框。对同一窗口外框调用 `setEnabled(true)` 可重新应用已保存的设置。

表中的 `setRole(item, role)` 表示 `WidgetChrome::setRole()` 或 `QuickChrome::setRole()`。在 QML 中，将相同的角色赋给 `WindowChrome.role`。

| 1.x 操作 | 2.0 操作 |
|---|---|
| `setTitleBar(bar)` | `setRole(bar, WindowChrome::Caption)` |
| `setHitTestVisible(item, true)` | `setRole(item, WindowChrome::Interactive)` |
| `setHitTestVisible(item, false)` | 用 `NoRole` 清除显式的 `Interactive` 角色，恢复继承。 |
| `setSystemButton(WindowAgentBase::Maximize, item)` | `setRole(item, WindowChrome::Maximize)` |
| `setSystemButtonArea(area)` | `setRole(area, WindowChrome::NativeButtonArea)` |
| `setSystemButtonAreaCallback()`、`ScreenRectCallback` | 在布局中预留可见项并指定 `NativeButtonArea`。该项的几何范围决定按钮区域。 |
| 替换或移除标题栏、系统按钮 | 如果旧项仍在窗口内，用 `setRole(oldItem, WindowChrome::NoRole)` 逐个清除过期角色，再分别设置新角色。 |
| `titleBar()`、`systemButton()`、`systemButtonArea()` 和注册信号 | 由应用保存控件引用。多个项可以使用同一角色。将原来连接到 `titleBarChanged`、`titleBarWidgetChanged` 和 `systemButtonChanged` 的更新逻辑移到角色赋值处。 |
| `isHitTestVisible(item)` | 使用 `role(item)` 查询显式角色。在 C++ 中用 `chrome->roleAt(point)` 查询窗口内某一点的实际角色。 |

按名称转换 `WindowAgentBase::SystemButton`。清除角色时，将 `Unknown` 转为 `NoRole`。`WindowIcon`、`Help`、`Minimize`、`Maximize` 和 `Close` 保留原名称。对于持久化的数值，按原版本的枚举转换后再保存为 2.0 角色。例如，整数 `5` 在 1.5.0 中表示 `Close`，在 2.0 中表示 `StayOnTop`。直接强制转换会改变按钮动作。新增的动作包括 `StayOnTop` 和 `FullScreen`。

`NoRole` 允许祖先角色生效。`Interactive` 显式保留普通输入。在 Quick 中，即使覆盖项的透明度为零，接收鼠标左键按下事件的覆盖项仍可能遮挡下方按钮。如果角色未生效，检查可见性、启用状态、裁剪和指针处理器。

直接使用 `QWindow *window` 时，可通过 C++ 命中测试指定自绘标题区域。坐标是相对于窗口的设备无关像素。命中测试函数优先于项的角色。自定义区域外返回 `NoRole`，以便继续查询项的角色。不要在函数中修改窗口。

```cpp
auto chrome = QWK::WindowChrome::of(window);
if (chrome) {
    chrome->setHitTestFunction([](QPoint point) {
        return point.y() < 36 ? QWK::WindowChrome::Caption : QWK::WindowChrome::NoRole;
    });
}
```

### 按钮动作

- 使用默认动作时，指定角色并移除原来的鼠标动作。自行实现键盘和辅助功能操作时，调用一次 `activateButton()`。内置控件已提供这些操作。
- 替换动作时，使用 `setButtonHandler()`。在处理函数内用 `performDefaultButtonAction()` 执行默认动作。在同一角色的处理函数内调用 `activateButton()` 会递归调用该处理函数。在 C++ 中传入 `{}`、在 QML 中传入 `null` 可清除处理函数。
- 通过 `buttonActivated` 观察激活，通过宿主窗口状态判断操作结果。处理函数可以拒绝执行动作。如果关闭确认还需覆盖系统快捷键，在 `closeEvent()` 或 QML 的 `onClosing` 中统一处理。

## 窗口设置

将传给 `setWindowAttribute()` 和 `windowAttribute()` 的字符串键改为强类型属性。直接指定一种特效，移除依次清空多个标志的逻辑。在 C++ 中使用相应的设置函数，例如 `chrome->setEffect(QWK::WindowChrome::Mica)`。在 QML 窗口上设置 `WindowChrome.effect: WindowChrome.Mica`。

| 1.x 键或取值 | 2.0 属性或操作 |
|---|---|
| `dwm-blur`、`acrylic-material`、`mica`、`mica-alt` | 分别将 `effect` 设为 `Blur`、`Acrylic`、`Mica` 或 `MicaAlt`。用 `NoEffect` 取消请求。 |
| macOS 的 `blur-effect` | 将 `true`、`"dark"` 和 `"light"` 转为 `Blur`，外观跟随窗口配色。将 `false` 和 `"none"` 转为 `NoEffect`。 |
| `glass-effect`、`glass-tint-color`、`glass-corner-radius` | 常规与透明玻璃分别使用 `LiquidGlass` 和 `LiquidGlassClear`。用 `effectTint` 和 `effectCornerRadius` 设置材质。用 `NoEffect` 关闭特效。 |
| `dwm-border-color` | 设置 `borderColor`。仅在非活动窗口需要不同颜色时设置 `inactiveBorderColor`。传入默认构造的 `QColor` 可清除颜色覆盖。 |
| `no-system-menu` | 用 `setSystemMenuEnabled(!noSystemMenu)` 将旧值取反。显式调用 `showSystemMenu()` 仍然有效。 |
| `no-system-buttons` | 用 `setNativeButtonsVisible(!noSystemButtons)` 将旧值取反。该设置作用于 macOS 原生按钮。 |
| `dark-mode` | 改用应用配色方案。通过 `QStyleHints` 修改配色会影响整个应用。 |
| `extra-margins`、`window-rect`、`border-thickness`、`title-bar-height` | 移除依赖这些键的原生边框计算。通过布局设置自定义标题栏尺寸。`borderWidth` 仅控制自绘边框的宽度，单位为设备无关像素。 |
| `win10-border-needed`、`windows-system-border-enabled` | 移除重复的上边框绘制。`QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)` 仅用于查询构建设置。 |

### 特效请求与回退

将原来对 `setWindowAttribute()` 返回值的判断拆分为能力检查和实际状态检查。`WindowChrome::isEffectSupported()` 查询后端能力，`effect()` 返回请求值，`activeEffect()` 返回最近确认的实际状态。在原生窗口创建前发出的请求可以稍后生效。如果 Windows 无法移除原特效，实际特效可能仍是原值。

在 Widgets 中，如果显示背景特效需要透明窗口，在创建原生窗口前设置 `Qt::WA_TranslucentBackground`。在 Quick 中，创建应用对象前调用 `QQuickWindow::setDefaultAlphaBuffer(true)`。保持窗口颜色透明，并将独立的不透明背景绑定到实际特效。以下示例在 Mica 不可用时显示纯色背景。

```qml
import QtQuick
import QWindowKit

Window {
    id: root
    width: 800
    height: 500
    visible: true
    color: "transparent"
    WindowChrome.effect: WindowChrome.isEffectSupported(WindowChrome.Mica)
                         ? WindowChrome.Mica : WindowChrome.NoEffect

    Rectangle {
        anchors.fill: parent
        visible: root.WindowChrome.activeEffect === WindowChrome.NoEffect
        color: "#f3f3f3"
    }
    TitleBar { width: parent.width }
}
```

### 主题与平台辅助接口

| 1.x 接口 | 2.0 调整 |
|---|---|
| `StyleAgent::systemTheme()`、`systemThemeChanged` | 读取 `QGuiApplication::styleHints()->colorScheme()`，监听 `QStyleHints::colorSchemeChanged`。处理 `Qt::ColorScheme::Unknown`。仅凭浅色或深色配色无法判断原来的 `HighContrast` 状态。 |
| `StyleAgent::systemAccentColor()`、`systemAccentColorChanged` | 读取 `QGuiApplication::palette().color(QPalette::Accent)`，在调色板变化时刷新。应用调色板可以覆盖系统颜色。 |
| `showSystemMenu(pos)` | 调用 `chrome->showSystemMenu(globalPos)`，传入以设备无关像素为单位的全局坐标。提供此命令前，检查 `WindowChrome::isFeatureSupported(WindowChrome::SystemMenu)`。 |
| `centralize()`、`raise()` | 根据目标屏幕的 `availableGeometry()` 将窗口外框居中。用宿主的 `raise()` 调整层叠顺序。需要激活时另行请求。窗口管理器可以限制定位和激活。 |
| `qwindowkit_windows.h`、`qwindowkit_linux.h`、`qwindowkit_x11.h`、`qwindowkit_wayland.h` | 移除这些头文件引用。用公开的能力查询接口判断 QWindowKit 行为，用 Qt 接口获取平台信息。QWindowKit 私有头文件不属于安装的 API。 |
| `QT_NATIVE_EVENT_RESULT_TYPE`、`QT_ENTER_EVENT_TYPE` | 在 Qt 6 事件处理函数签名中使用 `qintptr` 和 `QEnterEvent`，保留各重写函数所需的指针层级。 |

需要强制深色配色时，使用 `QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark)`。在同一对象上调用 `unsetColorScheme()` 可恢复跟随系统。Windows 11 的窗口圆角使用 `windowCornerPreference`。玻璃圆角半径仅作用于 macOS 材质。

## 迁移验证清单

| 检查项目 | 预期结果与排查方法 |
|---|---|
| 从部署目录独立启动 | 应用无需 1.x 路径即可加载选定的 2.0 模块。如果 QML 报告未知类型，检查导入版本、Quick 链接和静态资源初始化目标文件。 |
| 标题区域与输入 | 分别拖动标题栏空白处、编辑文本和打开菜单。只有拖动标题区域时窗口才移动。如果控件触发拖动，检查显式角色和继承角色。 |
| 按钮激活 | 分别单击一次完成最大化和还原。测试键盘和辅助功能激活。如果单击一次同时触发两次操作，检查重复连接。拒绝关闭请求后，窗口应保持打开。 |
| 生命周期与多窗口 | 使用 `setEnabled()` 禁用并重新启用窗口外框。确认禁用期间恢复系统边框，重新附着后恢复已保存的设置。重建原生句柄后逐个检查各窗口。 |
| 外观 | 检查活动与非活动边框、浅色与深色调色板以及不受支持的特效。如果窗口变得透明，检查不透明回退背景和 `activeEffect`。 |
| 原生行为 | 在 Windows 11 上检查最大化提示标志和贴靠布局。在 macOS 上检查进入和退出全屏前后的原生按钮位置。在 X11 和 Wayland 上使用目标窗口管理器或合成器检查拖动、调整大小和系统菜单。 |
