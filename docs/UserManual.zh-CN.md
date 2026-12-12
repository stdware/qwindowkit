<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# QWindowKit 用户手册

**语言：** [English](./UserManual.md) | 简体中文

本手册说明源码构建、应用集成、QML 类型和平台行为。[C++ API 参考](https://stdware.github.io/qwindowkit)由公开头文件生成。示例使用 2.0 接口。现有应用的升级步骤见[从 1.x 到 2.0 的迁移指南](./Migration.zh-CN.md)。

## 概念

一个**窗口外框**管理一个顶层窗口。显示窗口前，将窗口外框附着到宿主。应用以普通内容绘制标题栏。当前后端提供受支持的窗口操作。

**命中测试**将窗口内的位置映射到**角色**。拖动区域使用 `Caption`，交互控件使用 `Interactive`，窗口操作使用系统按钮角色。`NativeButtonArea` 为 macOS 原生按钮预留空间。**特效**是透过透明内容显示的原生窗口背景。

## 模块

QWindowKit 由三个库和一个可选的 Qt Designer 插件组成：

| 模块 | CMake 目标 | 内容 |
|---|---|---|
| Core | `QWindowKit::Core` | `QWK::WindowChrome` 和各平台后端 |
| Widgets | `QWindowKit::Widgets` | `QWK::WidgetChrome` 和标题栏控件 `QWK::TitleBar` |
| Quick | `QWindowKit::Quick` | `QWK::QuickChrome` 和 QML 模块 `QWindowKit`，包含类型 `WindowChrome`、`TitleBar` 和 `WindowButton` |
| Designer 插件 | 无 | Qt Designer 控件盒中的 `QWK::TitleBar` |

## 环境要求

| 组件 | 要求 |
|---|---|
| Qt | 6.9 或更高版本，包含 Qt Core 和 Qt Gui。Widgets 模块需要 Qt Widgets，Quick 模块需要 Qt Qml 和 Qt Quick，Designer 插件需要 Qt UiPlugin |
| C++ | C++20 |
| CMake | CMake 工程及调用该工程的构建入口要求 3.21 或更高版本。原生 qmake 构建不需要 CMake。所选生成器可能要求更高版本。 |
| 平台 | Windows 10 1809 或更高版本、macOS、使用 X11 或 Wayland 的 Linux。Qt 套件与编译器须支持目标系统。 |

构建 Core 需要 Qt Core 和 Qt Gui 的私有头文件。构建 Widgets 还需要 Qt Widgets 的私有头文件，构建 Quick 还需要 Qt Quick 的私有头文件。Qt 私有接口可能随次版本变化。安装后的 CMake 包只接受构建 QWindowKit 时使用的 Qt 次版本，例如以 Qt 6.12 构建时只接受 Qt 6.12.x。

X11 后端要求 Qt 启用 `xcb` 特性，Wayland 后端要求 Qt 启用 `wayland` 特性。其他 Linux 配置使用 Qt 后端。

库与应用须使用相同的 Qt 次版本、目标架构和兼容的 C++ ABI。查找静态安装包时还需要 Qt 私有目标。Quick 菜单示例使用 Qt Quick Controls。

## 构建与安装

### CMake 源码构建

以下 POSIX shell 示例从 2.0 分支构建两个界面模块。将 Qt 和安装前缀替换为绝对路径。

```sh
git clone --branch 2.0 https://github.com/stdware/qwindowkit
cd qwindowkit

cmake -S . -B build \
    -DCMAKE_PREFIX_PATH=/path/to/Qt \
    -DCMAKE_INSTALL_PREFIX=/path/to/install \
    -DQWINDOWKIT_BUILD_QUICK=ON

cmake --build build --config Release
cmake --install build --config Release
```

在 Windows 上使用 Visual Studio 开发人员命令提示符或匹配的 MinGW 环境。在 PowerShell 或 `cmd.exe` 中，将配置命令合并为一行并移除行尾反斜杠。Qt 前缀示例为 `C:/Qt/6.12.1/msvc2022_64`。

单配置生成器在未指定 `CMAKE_BUILD_TYPE` 时默认使用 Release。使用多配置生成器时，构建与安装的 `--config` 参数须一致。

在 Unix 平台上，Release 与 MinSizeRel 配置的可执行程序和动态库由链接器剥离符号，Debug 与 RelWithDebInfo 配置保留调试信息。在 macOS 上，除非设置了 `CMAKE_OSX_DEPLOYMENT_TARGET`，库以该 Qt 版本支持的最低 macOS 版本为部署目标构建。

### 原生 qmake 构建

在 Qt Creator 中打开 `QWindowKit.pro`，或在独立构建目录中使用所选 Qt 套件的 qmake。此工程直接使用 qmake、moc、rcc 和 qmltyperegistrar，无需安装 CMake。

```sh
mkdir build-qmake
cd build-qmake
qmake ../QWindowKit.pro -r "CONFIG+=release qwk_quick qwk_examples" QWK_PREFIX=/path/to/install
make
make install
```

使用 MSVC 时将 `make` 替换为 `nmake`，使用 MinGW 时替换为 `mingw32-make`。不同工具链、配置和链接方式应使用独立的构建目录。默认安装前缀为 `<构建目录>/install`。qmake 安装内容包括库、公开头文件、qmake 模块及所选的 QML 和 Designer 文件。其他构建系统的导出文件由基于 CMake 的构建提供。

默认启用 Core 和 Widgets。`CONFIG` 选项包括 `qwk_no_widgets`、`qwk_quick`、`qwk_static`、`qwk_designer`、`qwk_examples`、`qwk_qt_backend` 和 `qwk_no_system_borders`。Designer 依赖 Widgets。示例构建范围与启用的界面模块一致。

### MSBuild 与 Visual Studio

在 Visual Studio 开发者命令提示符中运行 MSBuild，CMake 版本须支持所选的 Visual Studio 生成器。

```bat
msbuild QWindowKit.proj /m /t:Install /p:Platform=x64 /p:Configuration=Release /p:QTDIR=C:\Qt\6.12.1\msvc2022_64 /p:QwkUseQuick=true /p:QwkPrefix=C:\sdk\QWindowKit
```

`Configure` 目标在 `QwkBuildDir` 中生成 Visual Studio 解决方案。默认目录为 `build/msbuild/<VisualStudioVersion>/<Platform>/<linkage>`。默认目标为 `Build`，另有 `Clean`、`Rebuild`、`Install` 和 `Package`。默认安装前缀为 `<QwkBuildDir>/install/<Configuration>`。`QwkStatic`、`QwkUseWidgets`、`QwkUseQuick`、`QwkDesigner` 和 `QwkExamples` 接受 `true` 或 `false`，仅 `QwkUseWidgets` 默认为 `true`。其他 CMake 选项通过 `QwkCMakeOptions` 传入。

### xmake 与 Meson 构建

两种构建方式均要求编译环境中有 CMake 和 Ninja。Qt 资源、模块导出和安装规则均由 CMake 生成。交叉编译请使用 CMake 入口。

```sh
xmake f -m release -k shared --qt=/path/to/Qt --quick=y
xmake
xmake install -o /path/to/install
```

```sh
meson setup meson-out --prefix=/path/to/install -Dcmake_prefix_path=/path/to/Qt -Dquick=true
meson compile -C meson-out
meson install -C meson-out
```

xmake 3.0 及以上版本支持 `-k static` 和 `debug`、`release`、`releasedbg`、`minsizerel` 四种模式。Meson 1.1 及以上版本支持 `-Ddefault_library=static` 和 `debug`、`release`、`debugoptimized`、`minsize` 四种构建类型。每个构建目录对应一种配置。两种入口均提供 `widgets`、`quick`、`designer_plugin`、`examples`、`tests`、`force_qt_backend` 和 `system_borders` 选项。例如，`--widgets=n` 和 `-Dwidgets=false` 均禁用 Widgets。

### CPack 归档

独立配置且启用安装的 CMake 项目支持二进制包和源码包。构建指定配置后执行以下命令。

```sh
cpack --config build/CPackConfig.cmake -C Release -B dist
cpack --config build/CPackSourceConfig.cmake -B dist
```

二进制包包含安装文件和许可证。应用程序仍需配套的 Qt 安装。Windows 上的默认格式为 ZIP，其他系统为 TGZ。源码包默认为 TGZ。CPack 的 `-G` 选项可选择其他生成器。多配置构建每次使用 `-C` 为二进制包选择一种配置。

### vcpkg overlay

overlay 端口从包含 `vcpkg-overlay/qwindowkit` 的本地源码树构建。请将 overlay 保留在源码树内，并选择包含 Qt 6.9 或更高版本的 vcpkg 注册表基线。清单模式下可以在 `vcpkg-configuration.json` 中添加以下配置。

```json
{
  "overlay-ports": [ "../qwindowkit/vcpkg-overlay" ]
}
```

在 `vcpkg.json` 的依赖列表中添加 `"qwindowkit"` 即可使用 Widgets，添加 `{ "name": "qwindowkit", "features": ["quick"] }` 可同时使用两个界面模块。`designer` 特性依赖 Widgets。设置 `"default-features": false` 后仅构建 Core 和显式选择的特性。链接方式由 triplet 决定。使用 vcpkg 工具链时，请链接下文的 CMake 目标。由于 vcpkg 使用独立的 Debug 库目录，端口不安装要求单一安装前缀的集成文件。

在 Windows 上构建 Qt 依赖时，请使用较短的构建路径。例如，可在 `vcpkg install` 命令中添加 `--x-buildtrees-root=C:/qwb`。

经典模式下，同时安装两个界面模块的命令为 `vcpkg install "qwindowkit[widgets,quick]" --overlay-ports=/path/to/qwindowkit/vcpkg-overlay --no-binarycaching`。端口目录之外的改动可能不会改变包缓存键。修改本地源码后，请从项目的安装目录中移除已安装的端口，并禁用二进制缓存重新安装。

### CMake 构建选项

| 选项 | 默认值 | 作用 |
|---|---|---|
| `QWINDOWKIT_BUILD_WIDGETS` | `ON` | 构建 QWKWidgets。 |
| `QWINDOWKIT_BUILD_QUICK` | `OFF` | 构建 QWKQuick。 |
| `QWINDOWKIT_BUILD_DESIGNER_PLUGIN` | `OFF` | 构建 Qt Designer 插件，该插件依赖 QWKWidgets。 |
| `QWINDOWKIT_BUILD_STATIC` | `OFF` | 构建静态库而不是共享库。 |
| `QWINDOWKIT_BUILD_EXAMPLES` | `OFF` | 构建 `examples/` 中的示例。 |
| `QWINDOWKIT_BUILD_TESTS` | `OFF` | 构建由 CTest 运行的测试。 |
| `QWINDOWKIT_BUILD_DOCUMENTATIONS` | `OFF` | 用 Doxygen 生成参考文档。 |
| `QWINDOWKIT_INSTALL` | `ON` | 添加安装规则。 |
| `QWINDOWKIT_ENABLE_CPACK` | 独立构建时为 `ON` | 仅在启用安装且项目位于顶层时添加 CPack 目标。 |
| `QWINDOWKIT_FORCE_QT_BACKEND` | `OFF` | 在所有平台上使用 Qt 后端，不提供原生功能。 |
| `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS` | `ON` | 保留 Windows 10 和 Windows 11 的系统边框与窗口阴影。 |

构建参考文档需要 Doxygen。首次构建或安装文档时，若构建目录中没有校验值匹配的主题文件，则下载指定版本的主题文件。 生成 HTML 参考文档时执行 `cmake --build build --config Release --target QWindowKit_RunDoxygen`。

### 输出目录

输出根目录默认为 `<build>/out`。按 `QWINDOWKIT_BUILD_DIR`、`QWINDOWKIT_BUILD_BASE_DIR`、`QMSETUP_BUILD_DIR` 的顺序，首个已定义的变量覆盖默认值。路径中不得包含生成器表达式。`QWINDOWKIT_BUILD_RUNTIME_DIR`、`QWINDOWKIT_BUILD_LIBRARY_DIR`、`QWINDOWKIT_BUILD_INCLUDE_DIR`、`QWINDOWKIT_BUILD_DATA_DIR` 和 `QWINDOWKIT_BUILD_DOC_DIR` 分别覆盖库构建的对应输出目录。

### 安装的文件

下表采用 CMake 安装的默认目录名。路径相对于安装前缀。`GNUInstallDirs` 可能选用 `lib64` 或特定架构的库目录。安装内容取决于已启用的模块和集成功能。

| 路径 | 内容 |
|---|---|
| `include/QWindowKit/` | `QWKCore/`、`QWKWidgets/` 和 `QWKQuick/` 中的公开头文件，以及生成的 `QWKCore/qwkconfig.h` |
| `lib/` | 库和导入库 |
| `bin/` | Windows 上的 DLL |
| `lib/cmake/QWindowKit/` | CMake 包 |
| `share/QWindowKit/integration/` | xmake 规则、Meson 子项目、构建模式映射和各配置的元数据 |
| `share/QWindowKit/integration/mkspecs/` | qmake 模块描述文件和链接规则 |
| `share/QWindowKit/msbuild/` | 采用 MSVC ABI 的 CMake 构建安装的 `QWindowKit.props` 及各配置的导入文件 |
| `qml/QWindowKit/` | 供 QML 工具使用的模块文件 `qmldir`、`QWKQuick.qmltypes`、`TitleBar.qml` 和 `WindowButton.qml` |
| `plugins/designer/` | Qt Designer 插件，在 `QWINDOWKIT_BUILD_DESIGNER_PLUGIN` 开启时安装 |
| `share/QWindowKit/init/` | 应用使用的模块与资源初始化源码 |
| `share/doc/QWindowKit/` | 启用文档时生成的 HTML 参考和标签文件 |

安装内容不包括 QWindowKit 私有头文件。在 Unix 上，默认安装 RPATH 按已安装二进制文件的相对位置查找同一安装树的库。调用方指定的 `CMAKE_INSTALL_RPATH` 优先。Qt 库、插件和 QML 依赖须单独部署。

## 在应用程序中集成

### CMake

同一次构建选择一种依赖来源。两种方式均提供「模块」一节列出的目标。

#### 已安装的包

```cmake
cmake_minimum_required(VERSION 3.21)
project(MyApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Widgets)
find_package(QWindowKit REQUIRED COMPONENTS Widgets)

qt6_add_executable(MyApp main.cpp mainwindow.cpp mainwindow.h)
set_target_properties(MyApp PROPERTIES AUTOMOC ON)
target_link_libraries(MyApp PRIVATE Qt6::Widgets QWindowKit::Widgets)
```

包通过 `CMAKE_PREFIX_PATH` 或 `QWindowKit_DIR` 查找：

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt;/path/to/install"
```

组件名区分大小写。`QWindowKit_AVAILABLE_COMPONENTS` 列出已安装的组件。必需组件缺失会导致包查找失败。可选组件或其 Qt 依赖不可用时，`QWindowKit_<Component>_FOUND` 为假。未指定组件时，包配置解析所有已安装模块的依赖。只链接已请求且查找成功的组件。

在 Apple 平台上，静态库使用方同时直接链接 Core 并通过界面模块间接链接 Core 时，可能收到重复链接警告。若 CMake 支持 CMP0156，在创建应用目标前设置该策略。

```cmake
if(POLICY CMP0156)
    cmake_policy(SET CMP0156 NEW)
endif()
```

#### 嵌入源码树

父工程可以直接构建 QWindowKit，无需安装，也无需调用 `find_package(QWindowKit)`。模块和安装选项须在 `add_subdirectory()` 之前设置。以下示例假设源码位于 `external/qwindowkit`，应用使用 Widgets。

```cmake
cmake_minimum_required(VERSION 3.21)
project(MyApp LANGUAGES CXX)
find_package(Qt6 6.9 REQUIRED COMPONENTS Widgets)

set(QWINDOWKIT_BUILD_WIDGETS ON)
set(QWINDOWKIT_INSTALL OFF)
add_subdirectory(external/qwindowkit)

qt6_add_executable(MyApp main.cpp mainwindow.cpp mainwindow.h)
set_target_properties(MyApp PROPERTIES AUTOMOC ON)
target_link_libraries(MyApp PRIVATE Qt6::Widgets QWindowKit::Widgets)
```

使用 Quick 时，父工程须查找 Qt Quick 组件，在添加子目录之前将 `QWINDOWKIT_BUILD_QUICK` 设为 `ON`，并链接 `QWindowKit::Quick`。只有独立构建提供 CPack 目标。

### xmake

```lua
set_languages("c++20")
includes("/path/to/install/share/QWindowKit/integration")

target("app")
    add_rules("qt.widgetapp")
    add_rules("qwindowkit", {modules = {"Widgets", "Quick"}})
    add_files("main.cpp")
```

### Meson

将安装目录中的 `share/QWindowKit/integration/meson` 复制到应用程序的 `subprojects/qwindowkit`。将 `qwk_dir` 设为原集成目录的绝对路径。Qt 依赖解析需要 `PATH` 中对应版本的 qmake 或 Qt 的 pkg-config 文件。

```meson
project('app', 'cpp', default_options: ['cpp_std=c++20', 'buildtype=release'])
qwk = subproject('qwindowkit', default_options: [
    'qwk_dir=/path/to/install/share/QWindowKit/integration',
    'modules=Widgets,Quick',
])
executable('app', 'main.cpp', dependencies: qwk.get_variable('qwk_dep'))
```

两种集成方式均要求构建配置和 Qt 次版本与安装包一致。模块列表可选择 Widgets、Quick 或两者。省略模块列表时仅使用 Core。集成文件将模块初始化源码加入应用程序，静态 Quick 构建的资源引用也包含在内。

### qmake

运行 qmake 前，将安装目录下的 `share/QWindowKit/integration` 加入 `QMAKEPATH`。只指定一个搜索根目录时，PowerShell 使用 `$env:QMAKEPATH = 'C:/sdk/QWindowKit/share/QWindowKit/integration'`，POSIX shell 使用 `export QMAKEPATH=/opt/qwindowkit/share/QWindowKit/integration`。

```qmake
CONFIG += c++20
CONFIG -= debug_and_release debug_and_release_target
QT += qwkwidgets qwkquick
```

仅使用 Core 时指定 `QT += qwkcore`。两个界面模块均自动引入 Core 及其 Qt 依赖。应用和安装包须使用相同的 Qt 次版本。默认使用与应用匹配的 Debug 或 Release 库。若安装了其他 CMake 配置，可在应用工程中设置 `QWK_CONFIGURATION = RelWithDebInfo` 或 `MinSizeRel`。

### Visual Studio 与 MSBuild

属性表 `share/QWindowKit/msbuild/QWindowKit.props` 为 Visual Studio 项目添加 QWindowKit 的包含目录、库目录和库：

1. 打开 **视图** > **其他窗口** > **属性管理器**。
2. 右键单击项目，选择 **添加现有属性表...**。
3. 选择安装目录中 `share\QWindowKit\msbuild` 下的 `QWindowKit.props`。

![属性管理器](./images/vs-guide-1.png)

![添加现有属性表](./images/vs-guide-2.png)

![选择 QWindowKit.props](./images/vs-guide-3.png)

也可在 `Microsoft.Cpp.props` 之后直接导入属性表。将 `QwkPrefix` 设为安装前缀。以下示例在普通 Visual C++ 工程中仅启用 Widgets。

```xml
<PropertyGroup>
  <QwkUseWidgets>true</QwkUseWidgets>
  <QwkUseQuick>false</QwkUseQuick>
  <QwkQtDir>$(QTDIR)</QwkQtDir>
</PropertyGroup>
<Import Project="$(QwkPrefix)\share\QWindowKit\msbuild\QWindowKit.props" />
```

属性表默认选择所有已安装的模块。要覆盖默认值，在导入前设置 `QwkUseWidgets`、`QwkUseQuick` 和 `QwkConfiguration`。配置默认为 `$(Configuration)`。平台和配置须与安装包匹配。普通 C++ 工程通过 `QwkQtDir` 或 `QTDIR` 指定 Qt 前缀。若已设置 `QtInstall`，属性表不会从 `QTDIR` 推导 `QwkQtDir`。

## Qt Widgets

### Widgets 应用

窗口包含原生子控件时，在构造 `QApplication` 前设置 `Qt::AA_DontCreateNativeWidgetSiblings`。否则 Qt 可能为同级控件创建原生窗口，影响命中测试。

`main.cpp`：

```cpp
#include <QtWidgets/QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);
    QApplication app(argc, argv);

    MainWindow window;
    window.resize(900, 600);
    window.show();
    return app.exec();
}
```

在 `mainwindow.h` 中声明继承 `QMainWindow` 的 `MainWindow`，并声明公开构造函数 `explicit MainWindow(QWidget *parent = nullptr)`。在 `mainwindow.cpp` 中，先将原有菜单栏交给 `TitleBar`，再替换菜单控件。

```cpp
#include "mainwindow.h"

#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>

#include <QWKWidgets/titlebar.h>
#include <QWKWidgets/widgetchrome.h>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    // 在窗口显示之前创建窗口外框，可以避免系统标题栏出现。
    QWK::WidgetChrome::of(this);

    menuBar()->addMenu(tr("&File"))->addAction(tr("E&xit"), this, &QWidget::close);

    auto titleBar = new QWK::TitleBar(this);
    titleBar->setMenuWidget(menuBar());
    setMenuWidget(titleBar);

    setCentralWidget(new QLabel(tr("Content"), this));
}
```

### 标题栏控件

`QWK::TitleBar` 分配系统按钮角色，并跟踪窗口标题、图标、状态和装饰提示。附着 `WidgetChrome` 后按钮动作生效。调用 `setStayOnTopButtonVisible(true)` 或 `setFullScreenButtonVisible(true)` 显示可选按钮。macOS 原生按钮可见时，标题栏隐藏图标与自绘按钮。

通过 `button(role)` 自定义图标。只有置顶按钮具有选中状态。最大化和全屏状态从窗口读取，相应的无障碍名称切换为「还原」和「退出全屏」。三个图标均以 `QIcon::On` 表示激活状态。样式表所用的子控件对象名见 `TitleBar` 类参考。

`Tab` 和 `Shift+Tab` 分别向前和向后移动焦点。`Enter` 和 `Space` 激活当前具有焦点的按钮。

以下示例替换最大化和还原图标。

```cpp
using namespace Qt::StringLiterals;

QIcon maximizeIcon;
maximizeIcon.addFile(u":/maximize.svg"_s, {}, QIcon::Normal, QIcon::Off);
maximizeIcon.addFile(u":/restore.svg"_s, {}, QIcon::Normal, QIcon::On);
titleBar->button(QWK::WindowChrome::Maximize)->setIcon(maximizeIcon);
```

```css
QWK--TitleBar { background: #2b2f3a; }
QWK--TitleBar > QAbstractButton#qwk-close-button:hover { background: #c42b1c; }
```

样式表用 `--` 代替 `::` 选择命名空间中的类。

### 自定义标题栏

使用自己标题栏的应用程序用 `QWK::WidgetChrome::setRole()` 声明控件的角色。该函数可以按任意顺序调用，也可以在控件加入窗口之前调用：

```cpp
auto chrome = QWK::WidgetChrome::of(this);

QWK::WidgetChrome::setRole(titleBar, QWK::WindowChrome::Caption);
QWK::WidgetChrome::setRole(searchEdit, QWK::WindowChrome::Interactive);
QWK::WidgetChrome::setRole(minimizeButton, QWK::WindowChrome::Minimize);
QWK::WidgetChrome::setRole(maximizeButton, QWK::WindowChrome::Maximize);
QWK::WidgetChrome::setRole(closeButton, QWK::WindowChrome::Close);
```

单击具有系统按钮角色的控件会执行该角色的动作，因此这些按钮无需连接。若把单击连接到相同的动作，动作会执行两次。「系统按钮」说明这些动作及其替换方式。

角色作用于控件本身及其没有自身角色的后代控件。因此，角色为 `Caption` 的控件内部的控件在获得 `Interactive` 或系统按钮角色之前会移动窗口。没有任何带角色控件覆盖的点为 `Interactive`。

命中测试找到该点上 Qt 会向其投递鼠标输入的最深控件，并使用其父链上最近的、已启用的带角色控件的角色。因此命中测试与 Qt 的鼠标输入一样遵循隐藏控件、遮罩和 `Qt::WA_TransparentForMouseEvents`。已禁用的控件把命中测试交给其祖先。

### Qt Designer 中的动态属性

控件的角色保存在其动态属性 `qwkChromeRole` 中。Qt Designer 在属性编辑器中通过 **添加动态属性** 添加该属性。属性值为角色名称的字符串（例如 `Caption`），或角色的 `int` 值：

```xml
<widget class="QWidget" name="titleBar">
 <property name="qwkChromeRole" stdset="0"><string notr="true">Caption</string></property>
 <widget class="QPushButton" name="closeButton">
  <property name="qwkChromeRole" stdset="0"><string notr="true">Close</string></property>
 </widget>
</widget>
```

Qt Designer 默认把字符串属性标记为可翻译，uic 随后会把字符串交给 `QCoreApplication::translate()`，单词的翻译会改变角色。因此该字符串必须标记为不可翻译，即写入 `notr="true"`。

命中测试在执行时读取每个控件的属性，因此属性可以在任何时候设置或修改。

### Qt Designer 插件

开启 `QWINDOWKIT_BUILD_DESIGNER_PLUGIN` 后，构建生成一个插件，把 `QWK::TitleBar` 加入控件盒的 **QWindowKit** 分组。Qt Designer 从 `QT_PLUGIN_PATH` 中每个目录的 `designer` 子目录加载插件，因此安装前缀在 `plugins/designer` 中包含该插件：

```sh
QT_PLUGIN_PATH=/path/to/install/plugins designer
```

使用共享库时，Designer 须能加载 QWKWidgets 及其依赖。在 Windows 上，将安装前缀下的 `bin` 目录加入 `PATH`。在 Unix 上，检查动态加载器的搜索路径。生成的窗体代码包含 `QWKWidgets/titlebar.h`。应用须链接 `QWindowKit::Widgets`。

### 原生子控件

对子控件请求 `Qt::WA_NativeWindow` 前，先设置 `Qt::WA_DontCreateNativeAncestors`，避免原生窗口创建请求向祖先控件传播。

```cpp
videoWidget->setAttribute(Qt::WA_DontCreateNativeAncestors);
videoWidget->setAttribute(Qt::WA_NativeWindow);
```

## Qt Quick

### QML 模块的注册

应用程序应在 xmake 或 Meson 集成中选择 Quick、链接 `QWindowKit::Quick`、在 qmake 中使用 `QT += qwkquick` 或导入随包提供的 MSBuild 属性表。这些集成方式在共享和静态构建中均保留 QML 注册代码和所链接模块的宿主解析器。应用程序可以直接使用 `import QWindowKit`，无需在 C++ 中引用模块。安装包不含独立的 QML 插件。只向其他引擎添加导入目录不足以加载模块。

项目提供的集成方式会自动注册模块。以下示例同时演示手动链接所需的显式调用，重复调用不会重复注册。手动链接时，在首次导入前调用 `QWK::registerQmlTypes()`，使用静态库时还须保留资源初始化代码。

`main.cpp`：

```cpp
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>

#include <QWKQuick/qwkquickglobal.h>

int main(int argc, char *argv[])
{
    // 特效要求窗口具有 Alpha 通道。
    QQuickWindow::setDefaultAlphaBuffer(true);
    QGuiApplication app(argc, argv);

    QWK::registerQmlTypes();
    QQmlApplicationEngine engine;
    engine.loadFromModule("MyQuickApp", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    return app.exec();
}
```

应用模块 `MyQuickApp` 包含 `Main.qml`。使用 `MenuBar` 的示例还需要 Qt Quick Controls 的 QML 导入模块。

```cmake
cmake_minimum_required(VERSION 3.21)
project(MyQuickApp LANGUAGES CXX)
find_package(Qt6 6.9 REQUIRED COMPONENTS Quick)
find_package(QWindowKit REQUIRED COMPONENTS Quick)
qt6_standard_project_setup(REQUIRES 6.9)
qt6_add_executable(MyQuickApp main.cpp)
qt6_add_qml_module(MyQuickApp
    URI MyQuickApp
    QML_FILES Main.qml
    IMPORT_PATH "${QWindowKit_QML_IMPORT_PATH}"
)
target_link_libraries(MyQuickApp PRIVATE Qt6::Quick QWindowKit::Quick)
```

### Quick 应用

在 `Main.qml` 的窗口内容区添加 `TitleBar`。为附加对象 `WindowChrome` 指定角色或窗口设置后，窗口可用时即创建窗口外框。

```qml
import QtQuick
import QtQuick.Controls
import QWindowKit

Window {
    width: 900
    height: 600
    visible: true
    title: qsTr("My Application")

    TitleBar {
        id: titleBar
        width: parent.width

        MenuBar {
            WindowChrome.role: WindowChrome.Interactive
            Menu {
                title: qsTr("&File")
                Action { text: qsTr("E&xit"); onTriggered: Qt.quit() }
            }
        }
    }
}
```

#### TitleBar

`title` 默认为窗口标题。`iconSource` 指定图标。`foregroundColor` 默认为调色板的窗口文字颜色，`backgroundColor` 默认为透明。默认属性 `content` 将子项放在图标和标题之间。嵌入控件使用 `WindowChrome.Interactive`。

装饰提示控制最小化、最大化、关闭和帮助按钮。未设置装饰提示时，`Qt.Window` 默认提供前三个按钮。可选属性 `stayOnTopButtonVisible` 和 `fullScreenButtonVisible` 默认为假。原生按钮可见时替代自绘系统按钮。只读属性 `nativeButtons`、`windowFlags`、`maximized`、`fullScreen` 和 `stayOnTop` 提供当前显示状态。在 Qt 6.9 中，外部修改窗口标志后，标题栏可能要等到下次显示时才刷新。

#### WindowButton

`role` 默认为 `WindowChrome.Close`。最大化、全屏和置顶的图形通过 `checked` 绑定对应的窗口状态。只有置顶按钮向无障碍接口提供可选中状态。颜色属性包括 `foregroundColor`、`hoverForegroundColor`、`hoverColor` 和 `pressColor`。

控件具有焦点时响应空格键、回车键和小键盘回车键。键盘与无障碍激活先将角色动作入队，再发出 `clicked()`。鼠标激活依据命中测试执行。不要在 `onClicked` 中再次调用该动作。

```qml
Rectangle {
    id: bar
    height: 32
    WindowChrome.role: WindowChrome.Caption

    Row {
        anchors.right: parent.right
        height: parent.height
        TextField { width: 200; WindowChrome.role: WindowChrome.Interactive }
        WindowButton {
            role: WindowChrome.Close
            height: parent.height
        }
    }
}
```

### 附加属性

附加类型 `WindowChrome` 为元素提供一个属性，并为元素和窗口提供窗口外框的属性：

| 属性 | 目标 | 内容 |
|---|---|---|
| `role` | Item | 元素的角色 |
| `enabled` | Item、Window | 窗口外框是否替换系统标题栏 |
| `maximizeButtonEnabled` | Item、Window | 最大化动作是否可用，只读 |
| `effect`、`activeEffect` | Item、Window | 请求的特效和生效的特效 |
| `effectTint`、`effectCornerRadius` | Item、Window | Liquid Glass 的着色和圆角半径 |
| `windowCornerPreference` | Item、Window | Windows 11 原生窗口的圆角偏好 |
| `borderColor`、`inactiveBorderColor` | Item、Window | 窗口边框在激活与非激活状态下的颜色 |
| `borderWidth` | Item、Window | 绘制的窗口边框的宽度 |
| `systemMenuEnabled` | Item、Window | 标题栏自动菜单请求及 Windows 后端对 Alt+Space 的处理 |
| `nativeButtonsVisible` | Item、Window | 原生窗口按钮是否可见 |
| `usesNativeButtons` | Item、Window | 只读。窗口外框已启用、后端支持原生按钮且 `nativeButtonsVisible` 为真时，原生按钮替代自绘按钮。 |
| `titleBarHeight`、`titleButtonWidth`、`nativeAreaWidth` | Item、Window | 只读。标题栏默认高度、按钮默认宽度和原生按钮区域默认宽度，单位为设备无关像素。 |

将可写附加属性赋值为 `undefined` 可恢复默认值。例如，`WindowChrome.effect = undefined` 取消特效请求，`WindowChrome.role = undefined` 移除元素的角色。C++ 代码调用对应的重置函数，例如 `chrome->resetEffect()` 或 `QuickChrome::resetRole(item)`。

窗口级属性和处理函数宜设置在窗口上，角色设置在元素上。元素加入窗口前，窗口属性的写入、重置和可调用的处理函数暂存于附加对象。即使窗口已有非默认值，待应用的重置仍会将该属性恢复为默认值。应用到窗口后，即使元素离开，这些设置仍保留在原窗口上。如果变更通知导致元素换窗，只有尚未应用的设置随元素转移。再次写入同一属性或处理函数会替换尚未应用的值。重置属性也适用此规则。调用动作时必须已存在窗口外框。

| 附加方法或信号 | 行为 |
|---|---|
| `isEffectSupported(effect)`、`isFeatureSupported(feature)` | 查询后端能力。 |
| `showSystemMenu(globalPos)` | 在以设备无关像素表示的全局坐标请求系统菜单。 |
| `activateButton(role, activation)`、`performDefaultButtonAction(role, activation)` | 激活角色或仅调用默认动作。激活类型默认为 `Click`。 |
| `queueButtonClick(role)` | 为当前原生附着安排单击动作。 |
| `setButtonHandler(role, handler)` | 设置接收数值型激活类型的可调用对象。传入 `null` 或 `undefined` 可清除处理函数。 |
| `buttonActivated(role, activation)` | 执行处理函数或默认动作后，若窗口外框仍存在，报告本次激活。 |
| `stayOnTopToggled()` | 默认置顶动作完成后发出，包括直接调用默认动作的情况。 |
| `hasButtonHint(flags, hint)` | 检查显式提示或隐式默认装饰。 |
| `titleButtonRoles()` | 按布局顺序返回内置按钮角色，不含单独布局的窗口图标。 |
| `isButtonChecked(role, maximized, fullScreen, stayOnTop)` | 返回指定窗口状态下该角色是否使用选中图形。只有 `Maximize`、`FullScreen` 和 `StayOnTop` 有选中图形。 |
| `isButtonEnabled(role, chromeEnabled, maximizeEnabled)` | 返回指定角色是否为按钮且窗口外框已启用。`Maximize` 角色还要求 `maximizeEnabled` 为真。 |

`buttonObjectName(role)` 返回内置按钮的对象名称。`buttonAccessibleName(role, checked)` 返回指定选中状态下的无障碍名称。两者对非按钮角色均返回空字符串。Widgets 和 Quick 共用 `QWK::TitleBar` 翻译上下文。`isButtonVisible(role, flags, stayOnTop, fullScreen)` 按窗口标志和两个可选按钮的显示设置判断角色是否可见。原生按钮替换和图标来源由标题栏另行处理。

C++ 用 `QWK::QuickChrome::setRole()` 声明元素的角色，用 `QWK::QuickChrome::of()` 获取窗口的窗口外框。

### 命中测试

命中测试按绘制顺序从前向后检查元素。无角色的装饰元素不阻挡输入。已启用且接受鼠标左键的 `MouseArea` 或指针处理器在接收范围内阻挡下层角色。系统按钮内部的接收器沿用该按钮的角色，除非接收器另有角色。模态遮罩和输入规则特殊的控件可以显式声明 `WindowChrome.Interactive`，使整个区域始终保留给应用程序。自定义命中测试函数仍具有最高优先级。

命中测试遵循完整变换、`containmentMask` 和祖先裁剪边界。祖先的包含遮罩不裁剪子元素。隐藏、禁用或被剔除的分支不参与命中测试。仅将不透明度设为 0 不会禁用输入。

### QML 工具

在应用的 `qt6_add_qml_module()` 调用中，将 `QWindowKit_QML_IMPORT_PATH` 传给 `IMPORT_PATH`，用法见 Quick 示例。安装包对应 `<prefix>/qml`，构建树对应输出根目录下的 `qml`。qmake Quick 模块将导入路径加入 `QML_IMPORT_PATH`。单独执行静态检查时，传入 `QWindowKit` 模块的父目录。

```sh
qmllint -I /path/to/install/qml Main.qml
```

## 窗口外框

### 生命周期

`WindowChrome::of()` 在第一次调用时创建窗口的窗口外框，之后返回同一个对象。`find()` 返回窗口外框但不创建。在窗口显示之前创建窗口外框可以避免系统标题栏出现，之后创建的窗口外框在创建时移除系统标题栏。

`setEnabled(false)` 解除后端附着，释放原生特效，移除外框添加的窗口标志，并禁用内置控件。禁用外框或销毁原生表面时，取消尚未完成的按下操作、延迟的图标单击和排队的激活动作。重新附着时应用已保存的设置。禁用期间仍可显式调用 `activateButton()` 和 `performDefaultButtonAction()`。

### 特效

即使平台不支持请求的特效，`setEffect()` 也会保存请求。通过 `isEffectSupported()` 查询后端能力，通过 `activeEffect()` 获取实际应用的特效。原生窗口不存在、窗口外框已禁用或请求不受支持时，通常返回 `NoEffect`。特效应用失败的诊断信息使用 `qwindowkit` 日志类别。

Windows 更换特效时先清除旧特效并恢复边距。若系统拒绝清除旧特效，则中止更换并记录警告，`activeEffect` 保留上次确认的生效值。

| 特效 | 平台 |
|---|---|
| `Blur` | Windows 10 及更高版本、macOS |
| `Acrylic`、`Mica` | Windows 11 |
| `MicaAlt` | Windows 11 22H2 及更高版本 |
| `LiquidGlass`、`LiquidGlassClear` | macOS 26 及更高版本 |

特效只在应用程序透明绘制的部分可见。Qt Widgets 窗口在其原生窗口创建之前设置 `Qt::WA_TranslucentBackground`，Qt Quick 窗口把颜色设为 `"transparent"`：

```cpp
setAttribute(Qt::WA_TranslucentBackground);
QWK::WidgetChrome::of(this)->setEffect(QWK::WindowChrome::Mica);
```

```qml
Window {
    id: root
    color: "transparent"
    WindowChrome.effect: WindowChrome.Mica

    Rectangle {
        anchors.fill: parent
        z: -1
        color: "#f3f3f3"
        visible: root.WindowChrome.activeEffect === WindowChrome.NoEffect
    }
}
```

如果 Qt Quick 窗口的颜色从透明变为不透明，`QQuickWindow::setColor()` 会清除 Alpha 缓冲区大小请求。已有的 D3D11 交换链仍可能使用 Alpha 通道。因此，窗口颜色保持透明，无特效时由背景矩形绘制不透明背景。

### 可选功能

`WindowChrome::isFeatureSupported()` 报告平台的可选能力：

| 功能 | 属性或函数 | 平台 |
|---|---|---|
| `SystemMenu` | `showSystemMenu()`、`systemMenuEnabled` | Windows、X11、Wayland |
| `NativeButtons` | `nativeButtonsVisible` | macOS |
| `WindowCornerPreference` | `windowCornerPreference` | 使用 Win32 后端的 Windows 11 |
| `BorderColor` | `borderColor`、`inactiveBorderColor`、`borderWidth` | 保留系统边框的 Windows 11，以及所有没有系统边框的窗口：关闭系统边框的 Windows、X11、Wayland 和 Qt 后端 |

不受支持功能的设置会保留，但没有作用。

### 窗口圆角

在 Windows 11 上，无论是否启用系统边框，`windowCornerPreference` 均可设置 [DWM 窗口圆角偏好](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwm_window_corner_preference)。`WindowChrome::CornerPreference` 的取值为 `DefaultCorners`（系统默认）、`SquareCorners`（直角）、`RoundedCorners`（圆角）和 `SmallRoundedCorners`（小圆角）。实际轮廓由 DWM 决定。例如，最大化窗口使用直角。该偏好不接受自定义半径，与 `effectCornerRadius` 相互独立。

```cpp
using QWK::WindowChrome;
if (WindowChrome::isFeatureSupported(WindowChrome::WindowCornerPreference))
    chrome->setWindowCornerPreference(WindowChrome::SmallRoundedCorners);
```

```qml
Window {
    WindowChrome.windowCornerPreference: WindowChrome.RoundedCorners
}
```

初始值不改变窗口已有的原生设置。成功覆盖原生设置后，选择 `DefaultCorners` 或禁用窗口装饰会恢复系统默认值。重新启用窗口装饰或重建原生窗口时会再次应用已保存的偏好。

### 窗口边框

`borderColor` 设置窗口激活时的边框颜色，`inactiveBorderColor` 设置窗口未激活时的边框颜色。非激活颜色无效（默认）时，两种状态都使用 `borderColor`；`borderColor` 无效时保留系统边框。窗口外框根据窗口选择实现方式：

- 在保留系统边框（`QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS`）的 Windows 上，Windows 11 由 DWM 为系统边框着色，并在每次激活状态变化时切换颜色。边框保持系统的宽度，因此 `borderWidth` 不起作用。Windows 10 无法为系统边框着色。
- 没有系统边框的窗口在其边缘内侧得到宽度为 `borderWidth` 设备无关像素的边框，由 `WidgetChrome` 和 `QuickChrome` 绘制在内容之上。关闭系统边框的 Windows、X11、Wayland 和 Qt 后端属于这种情况。窗口最大化或全屏时边框隐藏；边框不接收鼠标输入，也不参与命中测试。普通 `QWindow` 宿主不绘制边框。默认宽度为 1。
- 在 macOS 上，窗口的框架由 AppKit 绘制，其颜色无法修改。

`isFeatureSupported(BorderColor)` 报告后端能力。普通 `QWindow` 无法显示客户端绘制的边框。宽度为零时不绘制边框。负宽度按零存储。

```cpp
auto chrome = QWK::WidgetChrome::of(this);
chrome->setBorderColor(QColor(0x3d, 0x7e, 0xff));
chrome->setInactiveBorderColor(Qt::gray);
chrome->setBorderWidth(2);
```

```qml
Window {
    WindowChrome.borderColor: "#3d7eff"
    WindowChrome.inactiveBorderColor: "gray"
    WindowChrome.borderWidth: 2
}
```

### 命中测试函数

`setHitTestFunction()` 设置一个在元素角色之前确定某点角色的函数。该函数返回 `NoRole` 时由元素的角色决定。每次命中测试都会调用该函数，在 Windows 上也会从窗口过程中调用，因此它必须足够快，并且不得修改窗口。对于没有控件或 Qt Quick 元素的普通 `QWindow`，该函数是声明角色的唯一方式：

```cpp
auto chrome = QWK::WindowChrome::of(window);
chrome->setHitTestFunction([](QPoint pos) {
    return pos.y() < 32 ? QWK::WindowChrome::Caption : QWK::WindowChrome::NoRole;
});
```

`roleAt()` 返回某点的生效角色，用于诊断和测试。

### 双击标题区域

窗口可调整大小、未处于全屏且具有有效的最大化提示时，在 `Caption` 区域双击鼠标左键可切换最大化状态。显式指定 `Qt::WindowMaximizeButtonHint` 即具有该提示。没有装饰提示且类型为 `Qt::Window` 的窗口也具有该提示，包括默认的 Quick 窗口。

要禁用此操作，可保留其他装饰提示并去掉最大化提示，或将窗口设为固定大小。这些限制同样会阻止双击还原。自定义 `Maximize` 按钮处理函数不改变标题栏双击行为。

### 系统按钮

内置按钮、应用控件和自定义命中测试共用同一套角色动作。由窗口外框处理鼠标输入时，在相同按钮角色上按下并释放鼠标左键会将动作加入队列。开始移动或调整窗口大小时取消单击。

| 角色 | 默认动作 |
|---|---|
| `WindowIcon` | 单击后若在双击间隔内没有第二次单击，在该元素的左下角打开系统菜单。双击关闭窗口。 |
| `Help` | 请求「这是什么」模式，与 Windows 和 X11 上窗口框架的帮助按钮相同。`QApplication` 进入 `QWhatsThis` 的模式，不使用 Qt Widgets 的应用程序只收到 `QEvent::EnterWhatsThisMode`。 |
| `StayOnTop` | 切换 `Qt::WindowStaysOnTopHint`。窗口保持可见，其原生窗口不会重新创建。 |
| `Minimize` | 最小化窗口。最大化的窗口在还原时回到最大化状态。 |
| `Maximize` | 按双击标题区域的条件切换最大化状态。 |
| `FullScreen` | 切换全屏状态。此前最大化的窗口回到最大化状态。 |
| `Close` | 以自发的关闭事件关闭窗口，与系统的关闭按钮相同。窗口被模态窗口阻塞时，Qt 拒绝该事件。 |

仅支持 `SystemMenu` 的后端能通过 `WindowIcon` 打开菜单。在 Windows 上，原生图标路径在按下鼠标时打开菜单。为 `WindowIcon` 设置处理函数后，单击由窗口外框处理。

`setButtonHandler()` 替换角色动作。处理函数接收 `Click` 或 `DoubleClick`。只有 `WindowIcon` 会自动识别双击。在处理函数中使用 `performDefaultButtonAction()` 可调用默认动作并避免重入。`activateButton()` 同步调用已注册的处理函数或默认动作。如果窗口外框仍然存在，即使处理函数拒绝执行动作，也会发出 `buttonActivated` 信号。

```cpp
auto chrome = QWK::WidgetChrome::of(this);
chrome->setButtonHandler(QWK::WindowChrome::Close,
                         [this](QWK::WindowChrome::ButtonActivation) {
                             if (confirmClose())
                                 close();
                         });
```

```qml
TitleBar {
    Component.onCompleted: WindowChrome.setButtonHandler(WindowChrome.Close, function(activation) {
        confirmDialog.open()
    })
}
```

传入空的 C++ 函数对象或 QML `null` 可恢复默认动作。启用窗口外框后，只要默认动作可用或已安装自定义处理函数，`maximizeButtonEnabled` 就为真。自定义控件的键盘和无障碍操作可调用 `activateButton()`。鼠标单击已触发角色动作，无需重复调用。

## Windows

### 主题

Windows 后端按照 `QStyleHints::colorScheme()` 设置窗口边框，并在系统支持时请求相应的系统菜单主题。需要深色主题时，设置应用的配色方案。

```cpp
QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
```

`QStyleHints::unsetColorScheme()` 使 Qt 恢复系统主题。

在 Windows 11 上，带弹出动画的系统菜单可能在重绘前一直显示为空白。QWindowKit 仅在弹出该原生系统菜单时关闭动画。

### 系统边框

开启默认的 `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS` 时，窗口保留系统的左、右、下边框和阴影。Windows 10 不为这样的窗口绘制上边框，由窗口外框绘制。关闭该选项时窗口没有系统边框，窗口外框把边框扩展 1 像素以保留 DWM 的阴影，并自行绘制 `borderColor` 的边框。

在 Windows 11 上，自绘边框遵循 `windowCornerPreference`，窗口贴靠时使用直角。自绘边框可见时隐藏原生轮廓。将 `borderWidth` 设为 0 可恢复默认轮廓。

### 贴靠布局

在 Windows 11 上，指针悬停在可调整大小窗口的可用最大化按钮上时，系统可显示贴靠布局。保留最大化提示和 `Maximize` 角色。该功能还取决于 Windows 多任务处理设置。

### 使用 Direct3D 的 Qt Quick

在部分系统上，使用 Direct3D 11 或 Direct3D 12 渲染的 Qt Quick 窗口顶部会出现一条白线。在创建应用程序对象之前设置以下环境变量可以避免该白线：

```cpp
#ifdef Q_OS_WINDOWS
    qputenv("QSG_RHI_BACKEND", "d3d11");
    qputenv("QT_QPA_DISABLE_REDIRECTION_SURFACE", "1");
#endif
```

OpenGL 和 Vulkan 后端不设置 `QT_QPA_DISABLE_REDIRECTION_SURFACE`。

### 环境变量

| 变量 | 作用 |
|---|---|
| `QWK_DISABLE_FLICKER_WORKAROUND=1` | 禁用减轻 Direct3D 和 Vulkan 窗口在调整大小时闪烁的变通处理。 |

## macOS

### 原生窗口按钮

原生关闭、最小化和缩放按钮默认可见。将 `nativeButtonsVisible` 设为假可隐藏这些按钮。`NativeButtonArea` 角色使原生按钮在指定区域内居中。两种内置标题栏均提供该区域。

存在多个区域时，Widgets 按控件树顺序、Quick 按注册顺序选用首个可见区域。隐藏或移除最后一个可见区域后，原生按钮恢复原位。

```cpp
auto buttonArea = new QWidget(titleBar);
buttonArea->setFixedSize(76, 32);
QWK::WidgetChrome::setRole(buttonArea, QWK::WindowChrome::NativeButtonArea);
```

```qml
Item {
    width: 76
    height: titleBar.height
    WindowChrome.role: WindowChrome.NativeButtonArea
}
```

### 标题栏下方的内容

窗口内容延伸到系统标题栏的区域，系统的标题文字除全屏模式外隐藏。窗口外框启用期间，Qt Widgets 窗口忽略标题栏的安全区边距，使布局把标题栏放在顶部边缘。

### 特效

`Blur` 遵循窗口的配色方案。`LiquidGlass` 和 `LiquidGlassClear` 通过 `effectTint` 接受着色，通过 `effectCornerRadius` 接受圆角半径：

```cpp
chrome->setEffect(QWK::WindowChrome::LiquidGlass);
chrome->setEffectTint(QColor(255, 255, 255, 46));
chrome->setEffectCornerRadius(12);
```

| 默认 | 玻璃，常规 |
|:--:|:--:|
| ![默认](./images/macos/macos-default.png) | ![玻璃，常规](./images/macos/macos-glass-regular.png) |
| **玻璃，透明** | **玻璃，常规，圆角** |
| ![玻璃，透明](./images/macos/macos-glass-clear.png) | ![玻璃，常规，圆角](./images/macos/macos-glass-rounded.png) |
| **玻璃，常规，深色着色** | **玻璃，常规，浅色着色** |
| ![玻璃，深色着色](./images/macos/macos-glass-dark-tint.png) | ![玻璃，浅色着色](./images/macos/macos-glass-light-tint.png) |
| **模糊，深色** | **模糊，浅色** |
| ![模糊，深色](./images/macos/macos-blur-dark.png) | ![模糊，浅色](./images/macos/macos-blur-light.png) |

### 标题栏行为

自定义标题栏遵循「窗口外框」一节的双击规则，不读取「桌面与程序坞」的双击偏好设置。Cocoa 后端不提供系统菜单。

### 环境变量

| 变量 | 作用 |
|---|---|
| `QWK_DISABLE_SAFE_AREA_WORKAROUND=1` | 保留 Qt Widgets 的安全区边距，否则标题栏上方会留下一条空白。 |

## Linux

对应 Qt 功能可用时，`xcb` 插件选择 X11 后端，`wayland` 插件选择 Wayland 后端。两个后端均可请求原生移动和调整大小，均不提供原生背景特效。

`isFeatureSupported(SystemMenu)` 表示后端具有请求系统菜单的能力。X11 还需要窗口管理器支持相应消息，Wayland 还需要有效的输入座位、输入序列号和顶层表面。可设置 `QT_LOGGING_RULES=qwindowkit.debug=true` 查看跳过请求的原因。菜单是否显示由窗口管理器或合成器决定。

选项 `QWINDOWKIT_FORCE_QT_BACKEND` 在所有平台上使用 Qt 后端，该后端通过 Qt 移动窗口和调整窗口大小，没有系统菜单。

## 示例

启用 `QWINDOWKIT_BUILD_EXAMPLES` 和相应界面模块。Widgets 和 Quick 示例的目标分别为 `QWKExample_MainWindow` 与 `QWKExample_QML`。

| 示例 | 内容 |
|---|---|
| `examples/mainwindow` | 使用 `QWK::TitleBar` 的 Qt Widgets 窗口，标题栏中有菜单栏，提供浅色和深色样式表以及平台的特效和功能 |
| `examples/qml` | 使用 QML 类型 `TitleBar` 的 Qt Quick 窗口，提供包含配色方案和平台特效的上下文菜单 |

## 故障排除

### 标题栏控件无响应

在标题区域中为控件或模态遮罩声明 `Interactive`，可明确保留整个区域。Quick 中接受鼠标左键的输入接收器会自动阻挡下层按钮。仅用于绘制的元素不会阻挡输入。若仍有异常，应检查自定义命中测试函数是否优先返回了 `Caption` 或系统按钮角色。

### 贴靠布局未显示

检查按钮中心的 `roleAt()` 是否返回 `Maximize`，以及 `maximizeButtonEnabled` 是否为真。检查窗口的最大化提示、尺寸约束和全屏状态。

### 系统标题栏闪烁

在首次显示窗口前创建窗口外框。Widgets 应用在窗口构造函数中调用 `WidgetChrome::of()`。Quick 应用在初始 QML 组件中声明窗口设置或标题栏。

### 背景特效不可见

检查 `activeEffect` 和 `qwindowkit` 日志。若特效已激活，检查透明通道、窗口颜色及覆盖内容区的不透明控件。

### 停靠控件

不支持把 `QDockWidget` 作为窗口外框的窗口。为浮动的停靠控件创建窗口外框时，调试构建会输出警告。
