<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# QWindowKit User Manual

**Language:** English | [简体中文](./UserManual.zh-CN.md)

This manual covers source builds, application integration, QML types and platform behavior. The [C++ API reference](https://stdware.github.io/qwindowkit) is generated from the public headers. Examples use the 2.0 interface. For existing applications, see [Migration from 1.x to 2.0](./Migration.md).

## Concepts

A **window chrome** manages one top-level window. Attach it to the host before showing the window. The application supplies the title bar as ordinary content. The active backend provides the supported frame operations.

A **hit test** maps a window position to a **role**. Use `Caption` for dragging, `Interactive` for input controls and a system button role for a window action. `NativeButtonArea` reserves space for native macOS buttons. An **effect** is a native backdrop visible through transparent content.

## Modules

QWindowKit consists of three libraries and an optional Qt Designer plugin:

| Module | CMake target | Content |
|---|---|---|
| Core | `QWindowKit::Core` | `QWK::WindowChrome` and the platform backends |
| Widgets | `QWindowKit::Widgets` | `QWK::WidgetChrome` and the title bar widget `QWK::TitleBar` |
| Quick | `QWindowKit::Quick` | `QWK::QuickChrome` and the QML module `QWindowKit` with the types `WindowChrome`, `TitleBar` and `WindowButton` |
| Designer plugin | none | `QWK::TitleBar` in the widget box of Qt Designer |

## Requirements

| Component | Requirement |
|---|---|
| Qt | 6.9 or later, with Qt Core and Qt Gui. Qt Widgets for the Widgets module, Qt Qml and Qt Quick for the Quick module, Qt UiPlugin for the Designer plugin |
| C++ | C++20 |
| CMake | 3.21 or later for the CMake project and entry points that invoke it. Native qmake builds require no CMake. The selected generator can require a later version. |
| Platforms | Windows 10 version 1809 or later, macOS, Linux with X11 or Wayland. The Qt kit and compiler must support the target system. |

Building Core requires the private headers of Qt Core and Qt Gui. Widgets also requires the private headers of Qt Widgets, and Quick requires those of Qt Quick. The private interfaces can change between minor versions. The installed CMake package therefore accepts only the Qt minor version used to build QWindowKit, for example Qt 6.12.x for a build with Qt 6.12.

The X11 backend requires the `xcb` feature of Qt, and the Wayland backend requires the `wayland` feature of Qt. Other Linux configurations use the Qt backend.

Use the same Qt minor version, target architecture and compatible C++ ABI for the libraries and the application. A static installation also needs the private Qt targets at package discovery time. The Quick menu example uses Qt Quick Controls.

## Building and Installing

### CMake source build

The following POSIX shell example builds both UI modules from the 2.0 branch. Replace the Qt and installation prefixes with absolute paths.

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

On Windows, use a Visual Studio developer prompt or a matching MinGW environment. In PowerShell or `cmd.exe`, place the entire configure command on one line without the trailing backslashes. A typical Qt prefix is `C:/Qt/6.12.1/msvc2022_64`.

Single-configuration generators default to Release if `CMAKE_BUILD_TYPE` is unset. For multi-configuration generators, use the same `--config` value for build and installation.

On Unix platforms, the linker strips the executables and the shared libraries of the Release and MinSizeRel configurations. The Debug and RelWithDebInfo configurations keep their debug information. On macOS, the libraries are built for the oldest macOS version that the Qt version supports, unless `CMAKE_OSX_DEPLOYMENT_TARGET` is set.

### Native qmake build

Open `QWindowKit.pro` in Qt Creator or run qmake from the selected Qt kit in a separate build directory. This build uses qmake, moc, rcc and qmltyperegistrar directly. It requires no CMake installation.

```sh
mkdir build-qmake
cd build-qmake
qmake ../QWindowKit.pro -r "CONFIG+=release qwk_quick qwk_examples" QWK_PREFIX=/path/to/install
make
make install
```

Use `nmake` with MSVC or `mingw32-make` with MinGW in place of `make`. Use a separate build directory for each kit, configuration and linkage. The default installation prefix is `<build directory>/install`. The qmake installation contains the libraries, public headers, qmake modules and selected QML and Designer files. Use a CMake-based build for the other build systems' exports.

Core and Widgets are enabled by default. The `CONFIG` options are `qwk_no_widgets`, `qwk_quick`, `qwk_static`, `qwk_designer`, `qwk_examples`, `qwk_qt_backend` and `qwk_no_system_borders`. Designer requires Widgets. The examples correspond to the enabled UI modules.

### MSBuild and Visual Studio

Run MSBuild in the Visual Studio developer command prompt with a CMake version that supports the selected Visual Studio generator.

```bat
msbuild QWindowKit.proj /m /t:Install /p:Platform=x64 /p:Configuration=Release /p:QTDIR=C:\Qt\6.12.1\msvc2022_64 /p:QwkUseQuick=true /p:QwkPrefix=C:\sdk\QWindowKit
```

The `Configure` target generates the Visual Studio solution in `QwkBuildDir`. The default directory is `build/msbuild/<VisualStudioVersion>/<Platform>/<linkage>`. The default target is `Build`. Other targets include `Clean`, `Rebuild`, `Install` and `Package`. The default installation prefix is `<QwkBuildDir>/install/<Configuration>`. Set `QwkStatic`, `QwkUseWidgets`, `QwkUseQuick`, `QwkDesigner` and `QwkExamples` to `true` or `false`. Only `QwkUseWidgets` defaults to `true`. Use `QwkCMakeOptions` for additional CMake options.

### xmake and Meson builds

Both entry points require CMake and Ninja in the compiler environment. CMake generates the Qt resources, module exports and installation rules. Use the CMake entry point for cross-compilation.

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

xmake 3.0 or later accepts `-k static` and the modes `debug`, `release`, `releasedbg` and `minsizerel`. Meson 1.1 or later accepts `-Ddefault_library=static` and the build types `debug`, `release`, `debugoptimized` and `minsize`. Each build directory contains one configuration. Both entry points provide the options `widgets`, `quick`, `designer_plugin`, `examples`, `tests`, `force_qt_backend` and `system_borders`. For example, `--widgets=n` and `-Dwidgets=false` disable Widgets.

### CPack archives

A standalone CMake configuration with installation enabled provides binary and source packages. Run the following commands after building the selected configuration.

```sh
cpack --config build/CPackConfig.cmake -C Release -B dist
cpack --config build/CPackSourceConfig.cmake -B dist
```

The binary archive contains the installation and licenses. The application still requires a compatible Qt installation. The default format is ZIP on Windows and TGZ on other systems. The source archive uses TGZ. The `-G` option of CPack selects a different generator. For multi-configuration builds, select one configuration with `-C` per binary archive.

### vcpkg overlay

The overlay port builds the checkout that contains `vcpkg-overlay/qwindowkit`. Keep the overlay in the source tree. Select a vcpkg registry baseline with Qt 6.9 or later. A manifest project can add the following entry to `vcpkg-configuration.json`.

```json
{
  "overlay-ports": [ "../qwindowkit/vcpkg-overlay" ]
}
```

Add `"qwindowkit"` to the dependencies in `vcpkg.json` for Widgets, or use `{ "name": "qwindowkit", "features": ["quick"] }` for both UI modules. The `designer` feature requires Widgets. With `"default-features": false`, the port builds only Core and the explicitly selected features. The triplet determines the linkage. Use the CMake targets below with the vcpkg toolchain. The single-prefix integrations are omitted because vcpkg uses separate Debug library directories.

On Windows, use a short build path for Qt dependencies. For example, add `--x-buildtrees-root=C:/qwb` to `vcpkg install`.

In classic mode, the equivalent command for both modules is `vcpkg install "qwindowkit[widgets,quick]" --overlay-ports=/path/to/qwindowkit/vcpkg-overlay --no-binarycaching`. Changes outside the port directory can leave the package cache key unchanged. After local source changes, remove the installed port from the project installation and reinstall with binary caching disabled.

### CMake Build Options

| Option | Default | Effect |
|---|---|---|
| `QWINDOWKIT_BUILD_WIDGETS` | `ON` | Builds QWKWidgets. |
| `QWINDOWKIT_BUILD_QUICK` | `OFF` | Builds QWKQuick. |
| `QWINDOWKIT_BUILD_DESIGNER_PLUGIN` | `OFF` | Builds the Qt Designer plugin, which requires QWKWidgets. |
| `QWINDOWKIT_BUILD_STATIC` | `OFF` | Builds static libraries instead of shared libraries. |
| `QWINDOWKIT_BUILD_EXAMPLES` | `OFF` | Builds the examples in `examples/`. |
| `QWINDOWKIT_BUILD_TESTS` | `OFF` | Builds the tests, which CTest runs. |
| `QWINDOWKIT_BUILD_DOCUMENTATIONS` | `OFF` | Generates the reference documentation with Doxygen. |
| `QWINDOWKIT_INSTALL` | `ON` | Adds the installation rules. |
| `QWINDOWKIT_ENABLE_CPACK` | `ON` for standalone builds | Adds CPack targets only for a top-level build with installation enabled. |
| `QWINDOWKIT_FORCE_QT_BACKEND` | `OFF` | Uses the Qt backend on every platform, without native features. |
| `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS` | `ON` | Keeps the system borders and the frame shadow of Windows 10 and Windows 11. |

Documentation builds require Doxygen. The first documentation build or installation downloads the pinned theme files unless matching files are already available in the build directory. Build the HTML reference with `cmake --build build --config Release --target QWindowKit_RunDoxygen`.

### Output Directories

The output root defaults to `<build>/out`. The first defined variable in the order `QWINDOWKIT_BUILD_DIR`, `QWINDOWKIT_BUILD_BASE_DIR`, `QMSETUP_BUILD_DIR` overrides the default. Use a path without generator expressions. The variables `QWINDOWKIT_BUILD_RUNTIME_DIR`, `QWINDOWKIT_BUILD_LIBRARY_DIR`, `QWINDOWKIT_BUILD_INCLUDE_DIR`, `QWINDOWKIT_BUILD_DATA_DIR` and `QWINDOWKIT_BUILD_DOC_DIR` override individual library output directories.

### Installed Files

The table uses a CMake installation with default directory names. Paths are relative to the installation prefix. `GNUInstallDirs` may select `lib64` or an architecture-specific library directory. Only enabled modules and integrations contribute files.

| Path | Content |
|---|---|
| `include/QWindowKit/` | Public headers in `QWKCore/`, `QWKWidgets/` and `QWKQuick/`, and the generated `QWKCore/qwkconfig.h` |
| `lib/` | Libraries and import libraries |
| `bin/` | DLLs on Windows |
| `lib/cmake/QWindowKit/` | CMake package |
| `share/QWindowKit/integration/` | xmake rule, Meson subproject, build mode mapping and configuration-specific metadata |
| `share/QWindowKit/integration/mkspecs/` | qmake module descriptors and link rules |
| `share/QWindowKit/msbuild/` | `QWindowKit.props` and configuration-specific imports from CMake builds with the MSVC ABI |
| `qml/QWindowKit/` | QML module files `qmldir`, `QWKQuick.qmltypes`, `TitleBar.qml` and `WindowButton.qml` for the QML tools |
| `plugins/designer/` | Qt Designer plugin, if `QWINDOWKIT_BUILD_DESIGNER_PLUGIN` is on |
| `share/QWindowKit/init/` | Module and resource initialization sources for consumers |
| `share/doc/QWindowKit/` | HTML reference and tag file with documentation enabled |

Private QWindowKit headers are excluded. On Unix, the default install RPATH resolves sibling libraries relative to the installed binary. A caller-supplied `CMAKE_INSTALL_RPATH` takes precedence. Deploy Qt libraries, plugins and QML dependencies separately.

## Integration Into an Application

### CMake

Choose one dependency source for a given build. Both forms expose the targets listed under Modules.

#### Installed package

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

The package is found through `CMAKE_PREFIX_PATH` or `QWindowKit_DIR`:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt;/path/to/install"
```

Component names are case-sensitive. `QWindowKit_AVAILABLE_COMPONENTS` lists the installed components. Missing required components cause package discovery to fail. A missing optional component or its unavailable Qt dependency leaves `QWindowKit_<Component>_FOUND` false. Without a selection, the package resolves dependencies for all installed modules. Link only the requested components reported as found.

A static consumer that links Core both directly and through a UI module can receive a duplicate-library warning on Apple platforms. For CMake versions supporting CMP0156, set the policy before creating application targets.

```cmake
if(POLICY CMP0156)
    cmake_policy(SET CMP0156 NEW)
endif()
```

#### Embedded source tree

The parent project can build QWindowKit directly without installing it or calling `find_package(QWindowKit)`. Set module and installation options before `add_subdirectory()`. This example assumes a checkout at `external/qwindowkit` and builds a Widgets application.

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

For Quick, find the Qt Quick component in the parent, set `QWINDOWKIT_BUILD_QUICK` to `ON` before adding the directory and link `QWindowKit::Quick`. CPack targets are available only in a standalone build.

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

Copy the installed `share/QWindowKit/integration/meson` directory to `subprojects/qwindowkit` in the application. Set `qwk_dir` to the absolute path of the original integration directory. The Qt dependency requires a matching qmake on `PATH` or the Qt pkg-config files.

```meson
project('app', 'cpp', default_options: ['cpp_std=c++20', 'buildtype=release'])
qwk = subproject('qwindowkit', default_options: [
    'qwk_dir=/path/to/install/share/QWindowKit/integration',
    'modules=Widgets,Quick',
])
executable('app', 'main.cpp', dependencies: qwk.get_variable('qwk_dep'))
```

Both integrations require the same build configuration and Qt minor version as the installation. The module list selects Widgets, Quick or both. Omit the list for Core alone. The integration files add the module initialization sources to the application, including the resource references of a static Quick build.

### qmake

Add the installed `share/QWindowKit/integration` directory to `QMAKEPATH` before starting qmake. For a single search root, use `$env:QMAKEPATH = 'C:/sdk/QWindowKit/share/QWindowKit/integration'` in PowerShell or `export QMAKEPATH=/opt/qwindowkit/share/QWindowKit/integration` in a POSIX shell.

```qmake
CONFIG += c++20
CONFIG -= debug_and_release debug_and_release_target
QT += qwkwidgets qwkquick
```

For Core alone, use `QT += qwkcore`. Both UI modules include Core and their Qt dependencies. The application requires the Qt minor version of the installation. The default selection matches the Debug or Release build of the application. For other CMake configurations, set `QWK_CONFIGURATION = RelWithDebInfo` or `MinSizeRel` in the application project.

### Visual Studio and MSBuild

The property sheet `share/QWindowKit/msbuild/QWindowKit.props` adds the include directory, the library directory and the libraries of QWindowKit to a project of Visual Studio:

1. Open **View** > **Other Windows** > **Property Manager**.
2. Right-click the project and select **Add Existing Property Sheet...**.
3. Select `QWindowKit.props` in `share\QWindowKit\msbuild` of the installation directory.

![Property Manager](./images/vs-guide-1.png)

![Add Existing Property Sheet](./images/vs-guide-2.png)

![Selection of QWindowKit.props](./images/vs-guide-3.png)

Alternatively, import the property sheet after `Microsoft.Cpp.props`. Set `QwkPrefix` to the installation prefix. This example selects only Widgets in a plain Visual C++ project.

```xml
<PropertyGroup>
  <QwkUseWidgets>true</QwkUseWidgets>
  <QwkUseQuick>false</QwkUseQuick>
  <QwkQtDir>$(QTDIR)</QwkQtDir>
</PropertyGroup>
<Import Project="$(QwkPrefix)\share\QWindowKit\msbuild\QWindowKit.props" />
```

The property sheet selects all installed modules by default. Set `QwkUseWidgets`, `QwkUseQuick` and `QwkConfiguration` before the import to override the defaults. The configuration defaults to `$(Configuration)`. Match the installed platform and configuration. For a plain C++ project, specify the Qt prefix with `QwkQtDir` or `QTDIR`. If `QtInstall` is already set, the property sheet does not infer `QwkQtDir` from `QTDIR`.

## Qt Widgets

### Widgets application

For windows with native child controls, set `Qt::AA_DontCreateNativeWidgetSiblings` before constructing `QApplication`. Otherwise Qt can create native windows for sibling controls and change hit testing.

`main.cpp`:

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

In `mainwindow.h`, declare `MainWindow` as a `QMainWindow` subclass with a public `explicit MainWindow(QWidget *parent = nullptr)` constructor. In `mainwindow.cpp`, transfer the existing menu bar into `TitleBar` before replacing the menu widget.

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
    // A window chrome created before the window is shown avoids a visible system title bar.
    QWK::WidgetChrome::of(this);

    menuBar()->addMenu(tr("&File"))->addAction(tr("E&xit"), this, &QWidget::close);

    auto titleBar = new QWK::TitleBar(this);
    titleBar->setMenuWidget(menuBar());
    setMenuWidget(titleBar);

    setCentralWidget(new QLabel(tr("Content"), this));
}
```

### Title Bar Widget

`QWK::TitleBar` assigns system button roles and tracks the window title, icon, state and decoration hints. Attach `WidgetChrome` to enable the actions. To show the optional buttons, call `setStayOnTopButtonVisible(true)` or `setFullScreenButtonVisible(true)`. Visible native macOS buttons replace the icon and custom buttons.

Use `button(role)` to customize an icon. Only the stay-on-top button is checkable. Read the window state for maximization and full screen. The corresponding accessible names change to Restore and Exit full screen. All three icons use `QIcon::On` for their active glyphs. The `TitleBar` class reference lists the child object names for style sheets.

`Tab` and `Shift+Tab` move the focus forward and backward. `Enter` and `Space` activate the focused button.

The following example replaces the maximize and restore icons.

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

A style sheet selects a class in a namespace with `--` instead of `::`.

### Custom Title Bars

An application with its own title bar declares the roles of its widgets with `QWK::WidgetChrome::setRole()`. The function can be called in any order and before the widget is added to the window:

```cpp
auto chrome = QWK::WidgetChrome::of(this);

QWK::WidgetChrome::setRole(titleBar, QWK::WindowChrome::Caption);
QWK::WidgetChrome::setRole(searchEdit, QWK::WindowChrome::Interactive);
QWK::WidgetChrome::setRole(minimizeButton, QWK::WindowChrome::Minimize);
QWK::WidgetChrome::setRole(maximizeButton, QWK::WindowChrome::Maximize);
QWK::WidgetChrome::setRole(closeButton, QWK::WindowChrome::Close);
```

A click on a widget with a system button role performs the action of the role, therefore the buttons need no connections. A connection of the click to the same action would perform the action twice. "System Buttons" describes the actions and their replacement.

A role applies to the widget and to its descendants without a role of their own. A control inside a widget with the role `Caption` therefore moves the window until it receives the role `Interactive` or a system button role. A point that no widget with a role covers is `Interactive`.

The hit test finds the deepest widget at the point that Qt would deliver the mouse input to, and uses the role of the nearest enabled widget with a role on its parent chain. The hit test therefore respects hidden widgets, masks and `Qt::WA_TransparentForMouseEvents` in the same way as the mouse input of Qt. A disabled widget passes the hit test to its ancestors.

### Dynamic Property in Qt Designer

The role of a widget is stored in its dynamic property `qwkChromeRole`. Qt Designer adds the property with **Add Dynamic Property** in the property editor. The property holds the name of the role as a string, such as `Caption`, or its value as an `int`:

```xml
<widget class="QWidget" name="titleBar">
 <property name="qwkChromeRole" stdset="0"><string notr="true">Caption</string></property>
 <widget class="QPushButton" name="closeButton">
  <property name="qwkChromeRole" stdset="0"><string notr="true">Close</string></property>
 </widget>
</widget>
```

Qt Designer marks a string property as translatable by default, and uic then passes the string through `QCoreApplication::translate()`, so that a translation of the word would change the role. The string is therefore marked as not translatable, which writes `notr="true"`.

The hit test reads the property of each widget when it runs, therefore the property can be set or changed at any time.

### Qt Designer Plugin

With `QWINDOWKIT_BUILD_DESIGNER_PLUGIN`, the build produces a plugin that adds `QWK::TitleBar` to the group **QWindowKit** of the widget box. Qt Designer loads plugins from the `designer` subdirectory of every directory in `QT_PLUGIN_PATH`, therefore the installation prefix contains the plugin in `plugins/designer`:

```sh
QT_PLUGIN_PATH=/path/to/install/plugins designer
```

For a shared build, make QWKWidgets and its dependencies available to Designer. On Windows, add the installation's `bin` directory to `PATH`. On Unix, check the dynamic loader's search paths. The generated form includes `QWKWidgets/titlebar.h`. Link the application to `QWindowKit::Widgets`.

### Native Child Widgets

Set `Qt::WA_DontCreateNativeAncestors` before requesting `Qt::WA_NativeWindow` on a child. This prevents the request from propagating to its ancestors.

```cpp
videoWidget->setAttribute(Qt::WA_DontCreateNativeAncestors);
videoWidget->setAttribute(Qt::WA_NativeWindow);
```

## Qt Quick

### Registration of the QML Module

Select Quick in the xmake or Meson integration, link `QWindowKit::Quick`, use `QT += qwkquick` in qmake or import the supplied MSBuild property sheet. These integrations retain the QML registration and the host resolvers of the linked modules in shared and static builds. An application can use `import QWindowKit` without a C++ reference to the module. The installation contains no standalone QML plugin. Adding only the import directory to an unrelated engine is insufficient.

The supplied integrations register the module automatically. The example below also shows the explicit, idempotent call for manual linking. Call `QWK::registerQmlTypes()` before the first import and retain the resource initializers when linking static archives manually.

`main.cpp`:

```cpp
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>

#include <QWKQuick/qwkquickglobal.h>

int main(int argc, char *argv[])
{
    // Effects require a window with an alpha channel.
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

The application module `MyQuickApp` contains `Main.qml`. The `MenuBar` example also requires the Qt Quick Controls QML import.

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

### Quick application

In `Main.qml`, add `TitleBar` to the window content. A role or window setting on an attached `WindowChrome` object creates the chrome when a window is available.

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

`title` defaults to the window title. `iconSource` selects the icon. `foregroundColor` defaults to the palette window text color and `backgroundColor` to transparent. The default `content` property places children between the icon and the title. Use `WindowChrome.Interactive` for embedded controls.

The decoration hints control minimize, maximize, close and help. Without decoration hints, `Qt.Window` provides the first three. The optional `stayOnTopButtonVisible` and `fullScreenButtonVisible` properties default to false. Visible native buttons replace custom system buttons. The read-only properties `nativeButtons`, `windowFlags`, `maximized`, `fullScreen` and `stayOnTop` expose the displayed state. On Qt 6.9, external flag changes may require the next show event to refresh the title bar.

#### WindowButton

`role` defaults to `WindowChrome.Close`. Bind `checked` to the corresponding window state for the maximize, full screen and stay-on-top glyphs. Only stay-on-top exposes a checkable accessibility state. The color properties are `foregroundColor`, `hoverForegroundColor`, `hoverColor` and `pressColor`.

The focused control accepts Space, Return and keypad Enter. Keyboard and accessibility activation queue the role action before emitting `clicked()`. Mouse activation follows the hit test. Do not invoke the action again in `onClicked`.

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

### Attached Properties

The attached type `WindowChrome` provides one property for items and the properties of the window chrome for both items and windows:

| Property | Target | Content |
|---|---|---|
| `role` | Item | The role of the item |
| `enabled` | Item, Window | Whether the window chrome replaces the system title bar |
| `maximizeButtonEnabled` | Item, Window | Availability of the maximize action, read-only |
| `effect`, `activeEffect` | Item, Window | The requested effect and the effect in effect |
| `effectTint`, `effectCornerRadius` | Item, Window | The tint and the corner radius of Liquid Glass |
| `windowCornerPreference` | Item, Window | The requested corner style of the native window on Windows 11 |
| `borderColor`, `inactiveBorderColor` | Item, Window | The colors of the window border in the active and the inactive state |
| `borderWidth` | Item, Window | The width of the drawn window border |
| `systemMenuEnabled` | Item, Window | Automatic caption menu requests and Windows backend handling of Alt+Space |
| `nativeButtonsVisible` | Item, Window | Whether the native window buttons are visible |
| `usesNativeButtons` | Item, Window | Read-only. Native buttons replace custom buttons if the chrome is enabled, the backend supports native buttons and `nativeButtonsVisible` is true. |
| `titleBarHeight`, `titleButtonWidth`, `nativeAreaWidth` | Item, Window | Read-only. Default title bar height, button width and native button area width in device-independent pixels. |

Assign `undefined` to a writable attached property to restore its default value. For example, `WindowChrome.effect = undefined` removes the requested effect and `WindowChrome.role = undefined` removes the role of the item. In C++, call the corresponding reset function, such as `chrome->resetEffect()` or `QuickChrome::resetRole(item)`.

Set window-wide properties and handlers on the window and roles on individual items. Before an item joins a window, window property writes, resets and callable handlers are pending. A pending reset applies the default value even if the window already has a different value. Once applied, the settings remain on that window after the item leaves. If a change notification moves the item to another window, only unapplied settings follow the item. A newer write to a property or handler supersedes its pending value. The same rule applies to property resets. Action calls require an existing chrome.

| Attached method or signal | Behavior |
|---|---|
| `isEffectSupported(effect)`, `isFeatureSupported(feature)` | Query backend capabilities. |
| `showSystemMenu(globalPos)` | Request a system menu at a global position in device-independent pixels. |
| `activateButton(role, activation)`, `performDefaultButtonAction(role, activation)` | Activate the role or invoke only its default action. The default activation is `Click`. |
| `queueButtonClick(role)` | Schedule a click for the current native attachment. |
| `setButtonHandler(role, handler)` | Install a callable that receives the numeric activation. Use `null` or `undefined` to clear it. |
| `buttonActivated(role, activation)` | Report an activation after the handler or default action if the chrome survives. |
| `stayOnTopToggled()` | Reports completion of the default StayOnTop action, including direct calls. |
| `hasButtonHint(flags, hint)` | Test an explicit hint or an implicit default decoration. |
| `titleButtonRoles()` | Returns the built-in button roles in layout order, excluding the separate window icon. |
| `isButtonChecked(role, maximized, fullScreen, stayOnTop)` | Returns whether the indicated window state selects the active glyph for the role. Only `Maximize`, `FullScreen` and `StayOnTop` have active glyphs. |
| `isButtonEnabled(role, chromeEnabled, maximizeEnabled)` | Returns whether the role is a button and the chrome is enabled. The `Maximize` role also requires `maximizeEnabled`. |

The function `buttonObjectName(role)` returns the object name of a built-in button. `buttonAccessibleName(role, checked)` returns its accessible name for the checked state. Both functions return an empty string for other roles. Widgets and Quick use the translation context `QWK::TitleBar`. `isButtonVisible(role, flags, stayOnTop, fullScreen)` tests visibility against the window flags and the two optional button settings. The title bar handles native button replacement and the icon source separately.

C++ declares the role of an item with `QWK::QuickChrome::setRole()` and obtains the window chrome of a window with `QWK::QuickChrome::of()`.

### Hit Tests

The hit test follows reverse paint order. An unmarked decoration passes input through. An enabled `MouseArea` or pointer handler accepting the left mouse button blocks the roles behind it within its input area. A receiver inside a system button implements that button unless it declares another role. Declare `WindowChrome.Interactive` on modal overlays and controls with custom input policies to reserve an area independently of the accepted mouse buttons. A hit test function still takes precedence.

The test respects transforms, `containmentMask` and ancestor clips. An ancestor mask does not clip its children. Hidden, disabled and culled branches are excluded. Zero opacity alone does not disable input.

### QML Tooling

Use `QWindowKit_QML_IMPORT_PATH` as the `IMPORT_PATH` of the application's `qt6_add_qml_module()` call, as in the Quick example. An installed package points to `<prefix>/qml`. The build-tree target uses the build output's `qml` directory. The qmake Quick module adds the import path to `QML_IMPORT_PATH`. For standalone linting, pass the parent directory of the `QWindowKit` module.

```sh
qmllint -I /path/to/install/qml Main.qml
```

## Window Chrome

### Lifetime

`WindowChrome::of()` creates the window chrome of a window on the first call and returns the same object afterwards. `find()` returns the window chrome without creating one. A window chrome created before the window is shown avoids a visible system title bar. A window chrome created later removes the system title bar at that time.

`setEnabled(false)` detaches the backend, releases native effects and removes the window flags added by the chrome. Built-in controls become disabled. Disabling the chrome or destroying the native surface cancels pending presses, delayed icon clicks and queued activations. Reattachment applies the saved settings. Explicit `activateButton()` and `performDefaultButtonAction()` calls remain available while disabled.

### Effects

`setEffect()` stores a request even on unsupported platforms. Check `isEffectSupported()` for backend capability and `activeEffect()` for the applied backdrop. With no native window, disabled chrome or an unsupported request, the normal result is `NoEffect`. The `qwindowkit` logging category reports application failures.

Windows removes the previous effect and restores the frame margins before evaluating a replacement. If the system refuses to disable the previous effect, the replacement is skipped, a warning is logged and `activeEffect` retains the last confirmed effect.

| Effect | Platform |
|---|---|
| `Blur` | Windows 10 and later, macOS |
| `Acrylic`, `Mica` | Windows 11 |
| `MicaAlt` | Windows 11 22H2 and later |
| `LiquidGlass`, `LiquidGlassClear` | macOS 26 and later |

An effect is visible only through the parts of the window that the application paints transparently. A Qt Widgets window sets `Qt::WA_TranslucentBackground` before its native window is created, and a Qt Quick window sets its color to `"transparent"`:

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

If the window color changes from transparent to opaque, `QQuickWindow::setColor()` clears the alpha buffer size request. An existing D3D11 swapchain can still use an alpha channel. Keep the window transparent and use a background rectangle for the opaque color if no effect is active.

### Optional Features

`WindowChrome::isFeatureSupported()` reports the optional capabilities of the platform:

| Feature | Property or function | Platform |
|---|---|---|
| `SystemMenu` | `showSystemMenu()`, `systemMenuEnabled` | Windows, X11, Wayland |
| `NativeButtons` | `nativeButtonsVisible` | macOS |
| `WindowCornerPreference` | `windowCornerPreference` | Windows 11 with the Win32 backend |
| `BorderColor` | `borderColor`, `inactiveBorderColor`, `borderWidth` | Windows 11 with the system border, and every window without a system border: Windows with disabled system borders, X11, Wayland and the Qt backend |

A setting of an unsupported feature is kept and has no effect.

### Window Corners

On Windows 11, `windowCornerPreference` sets the [DWM corner preference](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwm_window_corner_preference) with or without system borders. The values of `WindowChrome::CornerPreference` are `DefaultCorners` (the system default), `SquareCorners`, `RoundedCorners` and `SmallRoundedCorners`. DWM determines the actual shape. For example, maximized windows have square corners. The preference accepts no custom radius and is independent of `effectCornerRadius`.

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

The initial value leaves the native setting untouched. After a successful override, selecting `DefaultCorners` or disabling the window chrome restores the system default. Reenabling the window chrome or recreating the native window reapplies the stored preference.

### Window Border

`borderColor` sets the color of the window border while the window is active, and `inactiveBorderColor` while it is inactive. An invalid inactive color, which is the default, applies `borderColor` in both states, and an invalid `borderColor` keeps the border of the system. The window chrome selects the mechanism from the window:

- On Windows with the system border, which `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS` keeps, DWM colors the system border on Windows 11 and switches the color at every change of the activation. The border keeps the width of the system, therefore `borderWidth` does not apply. Windows 10 cannot color the system border.
- A window without a system border receives a border of `borderWidth` device-independent pixels inside its edges, which `WidgetChrome` and `QuickChrome` draw above the content. This applies on Windows with disabled system borders, on X11, on Wayland and with the Qt backend. The border is hidden while the window is maximized or in full screen, receives no mouse input and takes no part in the hit test. A plain `QWindow` host draws no border. The default width is 1.
- On macOS, AppKit draws the frame of the window, whose color cannot be changed.

`isFeatureSupported(BorderColor)` reports a backend capability. A plain `QWindow` cannot display a client-side border. A zero width suppresses a drawn border. Negative widths are stored as zero.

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

### Hit Test Function

`setHitTestFunction()` sets a function that determines the role of a point before the roles of the items. The function returns `NoRole` to defer to the roles of the items. It is called for every hit test, on Windows also from the window procedure, and therefore must be fast and must not change the window. The function is the only way to declare roles for a plain `QWindow` without widgets or Qt Quick items:

```cpp
auto chrome = QWK::WindowChrome::of(window);
chrome->setHitTestFunction([](QPoint pos) {
    return pos.y() < 32 ? QWK::WindowChrome::Caption : QWK::WindowChrome::NoRole;
});
```

`roleAt()` returns the effective role of a point, which serves diagnostics and tests.

### Double Click on the Caption

A left double-click on `Caption` toggles maximization if the window is resizable, outside full screen and has an effective maximize hint. An explicit `Qt::WindowMaximizeButtonHint` qualifies. A window of type `Qt::Window` with no decoration hints also qualifies, including a default Quick window.

To disable this action, omit the maximize hint while retaining other decoration hints, or make the window fixed-size. These constraints also prevent restoration by double-click. A custom `Maximize` button handler does not change caption double-click behavior.

### System Buttons

Built-in buttons, application controls and custom hit tests share the same role actions. For mouse input handled by the chrome, a left press and release on the same button role queue its action. Starting a move or resize cancels the click.

| Role | Default action |
|---|---|
| `WindowIcon` | A click opens the system menu at the bottom left corner of the item if no second click follows within the double-click interval. A double click closes the window. |
| `Help` | Requests the What's This mode, as the help button of the window frame does on Windows and X11. A `QApplication` enters the mode of `QWhatsThis`, and an application without Qt Widgets receives `QEvent::EnterWhatsThisMode` only. |
| `StayOnTop` | Toggles `Qt::WindowStaysOnTopHint`. The window remains visible, and its native window is not recreated. |
| `Minimize` | Minimizes the window. A maximized window returns to the maximized state when it is restored. |
| `Maximize` | Toggles the maximized state under the conditions of a double click on the caption. |
| `FullScreen` | Toggles the full screen state. A window that was maximized before returns to the maximized state. |
| `Close` | Closes the window with a spontaneous close event, as the close button of the system does. Qt rejects the event while a modal window blocks the window. |

`WindowIcon` can open a menu only on backends with `SystemMenu` support. On Windows the native icon path opens the menu on press. Installing a handler for `WindowIcon` routes clicks through the chrome instead.

`setButtonHandler()` replaces a role action. The handler receives `Click` or `DoubleClick`. Automatic double-click recognition applies only to `WindowIcon`. Within a handler, use `performDefaultButtonAction()` to invoke the default without reentering the handler. `activateButton()` invokes the registered handler or the default action synchronously. If the chrome survives, `buttonActivated` reports the activation even if the handler declined the action.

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

Pass an empty C++ function or QML `null` to restore the default. An enabled chrome exposes `maximizeButtonEnabled` if the default action is available or a custom handler is installed. Use `activateButton()` for keyboard and accessibility actions on custom controls. Mouse clicks already activate the role.

## Windows

### Theme

The Windows backend uses `QStyleHints::colorScheme()` for the frame and requests a matching system menu theme where supported. To request a dark theme, set the application color scheme.

```cpp
QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
```

`QStyleHints::unsetColorScheme()` returns Qt to the system theme.

On Windows 11, QWindowKit opens the native system menu without animation because the animated menu can remain blank until a repaint. This setting applies only to that popup.

### System Borders

With `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS`, which is the default, the window keeps the left, right and bottom borders and the shadow of the system. Windows 10 draws no top border for such a window, and the window chrome paints it. Without the option, the window has no system borders, the window chrome extends the frame by 1 pixel so that the shadow of DWM remains, and the window chrome draws the border of `borderColor` itself.

On Windows 11, the drawn border follows `windowCornerPreference` and uses square corners while the window is snapped. The native outline is hidden while the custom border is visible. Setting `borderWidth` to 0 restores the default outline.

### Snap Layout

Windows 11 can display Snap Layout when the pointer hovers over a resizable window's enabled maximize button. Keep the maximize hint and the `Maximize` role. Availability also depends on Windows multitasking settings.

### Qt Quick With Direct3D

A Qt Quick window that renders with Direct3D 11 or Direct3D 12 can show a white line at its top edge on some systems. The following environment variables, set before the application object is created, avoid the line:

```cpp
#ifdef Q_OS_WINDOWS
    qputenv("QSG_RHI_BACKEND", "d3d11");
    qputenv("QT_QPA_DISABLE_REDIRECTION_SURFACE", "1");
#endif
```

`QT_QPA_DISABLE_REDIRECTION_SURFACE` is not set for the OpenGL and Vulkan backends.

### Environment Variables

| Variable | Effect |
|---|---|
| `QWK_DISABLE_FLICKER_WORKAROUND=1` | Disables the workaround that reduces the flicker of Direct3D and Vulkan windows during resizing. |

## macOS

### Native Window Buttons

Native close, minimize and zoom buttons are visible by default. Set `nativeButtonsVisible` to false to hide them. The `NativeButtonArea` role centers native buttons within the designated area. Both built-in title bars provide this area.

If several areas exist, the first visible candidate in widget tree order or Quick registration order is used. Hiding or removing the last visible area restores the native button positions.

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

### Content Under the Title Bar

The content of the window extends over the area of the system title bar, and the title text of the system is hidden except in full screen mode. A Qt Widgets window ignores the safe-area margins of the title bar while the window chrome is enabled, so that a layout places the title bar at the top edge.

### Effects

`Blur` follows the color scheme of the window. `LiquidGlass` and `LiquidGlassClear` accept a tint color through `effectTint` and a corner radius through `effectCornerRadius`:

```cpp
chrome->setEffect(QWK::WindowChrome::LiquidGlass);
chrome->setEffectTint(QColor(255, 255, 255, 46));
chrome->setEffectCornerRadius(12);
```

| Default | Glass, regular |
|:--:|:--:|
| ![Default](./images/macos/macos-default.png) | ![Glass, regular](./images/macos/macos-glass-regular.png) |
| **Glass, clear** | **Glass, regular, rounded** |
| ![Glass, clear](./images/macos/macos-glass-clear.png) | ![Glass, regular, rounded](./images/macos/macos-glass-rounded.png) |
| **Glass, regular, dark tint** | **Glass, regular, light tint** |
| ![Glass, dark tint](./images/macos/macos-glass-dark-tint.png) | ![Glass, light tint](./images/macos/macos-glass-light-tint.png) |
| **Blur, dark** | **Blur, light** |
| ![Blur, dark](./images/macos/macos-blur-dark.png) | ![Blur, light](./images/macos/macos-blur-light.png) |

### Title Bar Behavior

The custom caption follows the double-click rules in the Window Chrome section regardless of the Desktop & Dock preference. The Cocoa backend provides no system menu.

### Environment Variables

| Variable | Effect |
|---|---|
| `QWK_DISABLE_SAFE_AREA_WORKAROUND=1` | Keeps the safe-area margins of Qt Widgets, which otherwise leave an empty strip above the title bar. |

## Linux

The `xcb` plugin selects the X11 backend and the `wayland` plugin selects the Wayland backend if the corresponding Qt features are available. Both request native movement and resizing. Neither provides native backdrop effects.

`isFeatureSupported(SystemMenu)` reports backend capability. A menu request also needs a supporting window manager on X11 or a valid seat, input serial and top-level surface on Wayland. Enable `QT_LOGGING_RULES=qwindowkit.debug=true` to diagnose skipped requests. Display of a menu is controlled by the window manager or compositor.

The option `QWINDOWKIT_FORCE_QT_BACKEND` uses the Qt backend on every platform, which moves and resizes the window through Qt and has no system menu.

## Examples

Enable `QWINDOWKIT_BUILD_EXAMPLES` and the corresponding UI modules. The Widgets and Quick targets are `QWKExample_MainWindow` and `QWKExample_QML`, respectively.

| Example | Content |
|---|---|
| `examples/mainwindow` | Qt Widgets window with `QWK::TitleBar`, a menu bar in the title bar, light and dark style sheets, and the effects and features of the platform |
| `examples/qml` | Qt Quick window with the QML type `TitleBar` and a context menu with the color scheme and the effects of the platform |

## Troubleshooting

### Unresponsive title bar controls

Assign `Interactive` to a control or modal overlay in a caption to reserve its entire area. In Quick, receivers of left mouse presses block the buttons behind them. Decorations alone do not block input. Check whether a custom hit test function returns `Caption` or a system button role first.

### Missing Snap Layout

Check that `roleAt()` returns `Maximize` at the center of the button and that `maximizeButtonEnabled` is true. Check the maximize hint, size constraints and full screen state.

### System title bar flicker

Create the chrome before the first show. For a widget, call `WidgetChrome::of()` in the window constructor. For Quick, declare a window setting or a title bar in the initial QML component.

### Missing backdrop

Check `activeEffect` and the `qwindowkit` log. If the effect is active, inspect the alpha buffer, window color and opaque controls covering the content.

### Dock Widgets

`QDockWidget` is not supported as a window of a window chrome. Debug builds print a warning if a window chrome is created for a floating dock widget.
