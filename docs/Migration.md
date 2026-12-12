<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# QWindowKit migration from 1.x to 2.0

**Language:** English | [简体中文](./Migration.zh-CN.md)

Version 2.0 requires source changes and a rebuild of applications and plugins that use the 1.x agents. The examples use the [1.5.0 release](https://github.com/stdware/qwindowkit/tree/1.5.0) as the starting point. The [1.x development snapshot](https://github.com/stdware/qwindowkit/tree/3a5e279205f3479cd16fe1f8e3214615aec5e514) also includes `no-system-menu`, `dwm-border-color`, the glass settings and `QWindowKit_QT_VERSION_MAJOR`. Skip those entries for 1.5.0.

In 1.x an application usually connected the button click to a window operation. In 2.0 assigning the role also enables its default mouse action. A retained maximize handler can maximize and immediately restore the window on a single click.

| Application | Migration path |
|---|---|
| Widgets with an existing title bar | Keep the layout and assign roles to its controls. See [Qt Widgets](#migration-widgets). |
| QML or a C++ host with Quick content | Replace agent registration and setup with the 2.0 module and attached properties. See [Qt Quick](#migration-quick). |
| A plain `QWindow` or a custom drawing surface | Use `WindowChrome::of()` and a hit test function. See [Roles and hit tests](#migration-roles). |

For current requirements, platform limits and QML contracts, see the [user manual](./UserManual.md). The [C++ API reference](https://stdware.github.io/qwindowkit) covers individual classes and functions.

## Build and deployment

1. Record the Qt kit, enabled modules, linkage and build configurations of every application and plugin in the process. Search the source tree, `.ui` files, QML imports and build scripts for `WindowAgent`, `StyleAgent`, `setWindowAttribute`, `registerTypes`, `QWindowKit 1.0` and `QWINDOWKIT_`. For generated forms, edit the source `.ui` files.
2. Select a toolchain that meets the [requirements](./UserManual.md#requirements). Use a separate build directory and installation prefix for 2.0.
3. Remove stale `QWindowKit_DIR` values and 1.x include, library and QML import paths. Reconfigure and rebuild the application and its plugins against the same Qt and QWindowKit installations.

### CMake

Replace the 1.x package lookup and link commands with the [installed package example](./UserManual.md#installed-package). For the Widgets example below, include only `main.cpp` in the executable target. For other applications, select components and targets from the [module table](./UserManual.md#modules).

| 1.x configuration | 2.0 change |
|---|---|
| Qt 5 and Qt 6 selection, `QWindowKit_QT_VERSION_MAJOR` | Select Qt 6 directly. Remove branches that depend on the package variable. |
| `QWINDOWKIT_FORCE_QT_WINDOW_CONTEXT` | Use `QWINDOWKIT_FORCE_QT_BACKEND`. For C++ checks, include `<QWKCore/qwkconfig.h>` and `<QWKCore/qwkglobal.h>` and use `QWINDOWKIT_CONFIG(FORCE_QT_BACKEND)`. |
| `QWINDOWKIT_ENABLE_STYLE_AGENT` | Remove the option and associated preprocessor checks. Use Qt theme notifications. |
| `QWINDOWKIT_BUILD_WIDGETS`, `QWINDOWKIT_BUILD_QUICK`, `QWINDOWKIT_BUILD_STATIC`, `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS` | Keep the required settings. Enable Quick explicitly for a source build that uses QML. |
| A separate qmsetup dependency for QWindowKit | Remove the dependency if no other part of the project uses it. Set the module options before `add_subdirectory()` for an embedded source build. |

### qmake and MSBuild

- Remove manual imports of `QWKCore.pri`, `QWKWidgets.pri` and `QWKQuick.pri`. Select modules through the [qmake integration](./UserManual.md#qmake) and regenerate the makefiles.
- Replace old property sheets with the [MSBuild integration](./UserManual.md#visual-studio-and-msbuild). Remove duplicate manual library entries after checking the configuration and platform.

<a name="migration-widgets"></a>

## Qt Widgets

### Existing title bars

The following 1.5.0 fragment runs in a window constructor after the title bar, search field and close button have been created. The application supplies the close action.

```cpp
auto agent = new QWK::WidgetWindowAgent(this);
agent->setup(this);
agent->setTitleBar(titleBar);
agent->setHitTestVisible(searchEdit);
agent->setSystemButton(QWK::WindowAgentBase::Close, closeButton);
connect(closeButton, &QPushButton::clicked, this, &QWidget::close);
```

In 2.0, replace `<QWKWidgets/widgetwindowagent.h>` with `<QWKWidgets/widgetchrome.h>`. Call `of()` before showing the window. Assign roles after creating the controls and remove the connection to `close()`.

```cpp
using QWK::WidgetChrome;
using QWK::WindowChrome;

WidgetChrome::of(this);
WidgetChrome::setRole(titleBar, WindowChrome::Caption);
WidgetChrome::setRole(searchEdit, WindowChrome::Interactive);
WidgetChrome::setRole(closeButton, WindowChrome::Close);
```

A child of a caption can inherit its drag behavior. Assign `Interactive` to editors, menus and application buttons that must receive ordinary input. A button with an application-specific action can keep its existing click connection if its role is `Interactive`.

### Built-in title bar

If the old title bar contained only a menu, title and standard buttons, replace the custom layout with `QWK::TitleBar`. In a `QMainWindow`, pass the existing menu bar to the title bar before calling `QMainWindow::setMenuWidget()`. Otherwise the main window can delete the menu bar during replacement.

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

Set the `qwkChromeRole` dynamic property on each relevant widget. Use the role name and disable translation. Continue to call `WidgetChrome::of()` for the host window. If a form contains custom properties named `qwkTitleBar`, `qwkSystemButton`, `qwkHitTestVisible` or `qwkSystemButtonArea`, use `Caption`, the named system button role, `Interactive` or `NativeButtonArea` respectively. Remove the old properties after conversion.

```xml
<property name="qwkChromeRole" stdset="0">
    <string notr="true">Caption</string>
</property>
```

<a name="migration-quick"></a>

## Qt Quick

### Registration and imports

1. Replace `import QWindowKit 1.0` with `import QWindowKit` or `import QWindowKit 2.0` in every QML document, including reusable components. Rebuild cached QML and resources.
2. With the supplied build integrations, link the Quick module and remove `QWK::registerTypes(&engine)`. For manual linking, include `<QWKQuick/qwkquickglobal.h>` and call `QWK::registerQmlTypes()` before the first import. Retain the resource initialization objects when linking static archives manually.
3. Pass `QWindowKit_QML_IMPORT_PATH` to `IMPORT_PATH` in `qt6_add_qml_module()` for tooling. For standalone checks use `qmllint -I <prefix>/qml Main.qml`. The installation contains no standalone runtime QML plugin. An import path alone cannot register the C++ types.

### QML windows

The 1.5.0 example uses `WindowAgent` and registers the items after construction.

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

In 2.0 remove the `WindowAgent` object and the setup block. Use the attached `WindowChrome` type on the window and its items. The built-in `TitleBar` provides the caption and system buttons, including the native button area on macOS. The following `Main.qml` adds a search field.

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

To retain a custom layout, replace the `TitleBar` block with the following item. This variant uses a custom close button on every platform. Set `WindowChrome.nativeButtonsVisible: false` on the enclosing `Window` if the application also replaces the native macOS buttons.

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

Use `role` on a `WindowButton` and `WindowChrome.role` on an ordinary item. Remove an old `onClicked: root.close()` on a control with the `Close` role. If a project already uses custom `WindowAgent` attached properties, replace each according to its purpose. The 1.5.0 example above uses the agent methods.

### C++ and reusable items

Replace `<QWKQuick/quickwindowagent.h>` with `<QWKQuick/quickchrome.h>`. For a `QQuickWindow *window` and a `QQuickItem *bar`, use `QWK::QuickChrome::of(window)` and `QWK::QuickChrome::setRole(bar, QWK::WindowChrome::Caption)`. An item role can also create the chrome when the item joins a window.

Place window settings and handlers on the window. An unattached item can hold pending writes. Applied settings remain with the original window if the item moves. Only pending writes follow the item. An action such as `activateButton()` requires an existing chrome.

<a name="migration-roles"></a>

## Roles and hit tests

Replace `<QWKCore/windowagentbase.h>` with `<QWKCore/windowchrome.h>` for shared code. Each host owns at most one chrome. Repeated `of()` calls return the existing object. Use `find()` for a lookup without creation. Check for a null result if a callback can destroy the object during creation. Remove per-agent ownership and repeated setup after native handle recreation. To temporarily restore the system frame, call `setEnabled(false)`. Reenable the same chrome with `setEnabled(true)` to reapply the saved settings.

The table uses `setRole(item, role)` for either `WidgetChrome::setRole()` or `QuickChrome::setRole()`. In QML, assign the same role to `WindowChrome.role`.

| 1.x operation | 2.0 operation |
|---|---|
| `setTitleBar(bar)` | `setRole(bar, WindowChrome::Caption)` |
| `setHitTestVisible(item, true)` | `setRole(item, WindowChrome::Interactive)` |
| `setHitTestVisible(item, false)` | Clear an explicit `Interactive` role with `NoRole` to resume inheritance. |
| `setSystemButton(WindowAgentBase::Maximize, item)` | `setRole(item, WindowChrome::Maximize)` |
| `setSystemButtonArea(area)` | `setRole(area, WindowChrome::NativeButtonArea)` |
| `setSystemButtonAreaCallback()`, `ScreenRectCallback` | Reserve a visible item in the layout and assign `NativeButtonArea`. Its geometry determines the button area. |
| Replacement or removal of a title bar or system button | Clear each obsolete assignment with `setRole(oldItem, WindowChrome::NoRole)` if the old item remains in the window. Assign the new roles separately. |
| `titleBar()`, `systemButton()`, `systemButtonArea()` and registration signals | Keep references to the controls in the application. Multiple items can share a role. Replace `titleBarChanged`, `titleBarWidgetChanged` and `systemButtonChanged` connections with updates at the point of assignment. |
| `isHitTestVisible(item)` | Use `role(item)` for the explicit assignment. Use `chrome->roleAt(point)` in C++ for the effective role at a window position. |

Translate `WindowAgentBase::SystemButton` by name. Map `Unknown` to `NoRole` when removing an assignment. `WindowIcon`, `Help`, `Minimize`, `Maximize` and `Close` retain their names. Convert persisted values using the original enumeration before storing 2.0 roles. For example, the integer `5` represents `Close` in 1.5.0 and `StayOnTop` in 2.0. A direct cast would change the action. `StayOnTop` and `FullScreen` are available as additional actions.

`NoRole` permits an ancestor's role to apply. `Interactive` explicitly reserves ordinary input. In Quick, an overlay that accepts left presses can block a button beneath it even at zero opacity. Check visibility, enabled state, clipping and pointer handlers if a role appears ineffective.

For a plain `QWindow *window`, a C++ hit test can identify a custom caption. Coordinates are window-local device-independent pixels. The function runs before item roles. Return `NoRole` outside the custom region to allow normal item lookup. Avoid changing the window from the function.

```cpp
auto chrome = QWK::WindowChrome::of(window);
if (chrome) {
    chrome->setHitTestFunction([](QPoint point) {
        return point.y() < 36 ? QWK::WindowChrome::Caption : QWK::WindowChrome::NoRole;
    });
}
```

### Button actions

- For a default action, assign the role and remove the old mouse action. For custom keyboard and accessibility paths, call `activateButton()` once. The supplied controls already implement these paths.
- For a replacement action, use `setButtonHandler()`. Inside the handler, `performDefaultButtonAction()` runs the default action. Calling `activateButton()` for the same role inside its handler would invoke the handler recursively. Clear the handler with `{}` in C++ or `null` in QML.
- Observe `buttonActivated` for activation and the host window state for the result. A handler may decline an action. Keep application-wide close confirmation in `closeEvent()` or QML `onClosing` if it must also cover system shortcuts.

## Window settings

Replace string keys passed to `setWindowAttribute()` and `windowAttribute()` with typed properties. Set a single effect instead of clearing several flags in sequence. In C++ use the corresponding setter, such as `chrome->setEffect(QWK::WindowChrome::Mica)`. In QML use `WindowChrome.effect: WindowChrome.Mica` on the window.

| 1.x key or value | 2.0 property or action |
|---|---|
| `dwm-blur`, `acrylic-material`, `mica`, `mica-alt` | Set `effect` to `Blur`, `Acrylic`, `Mica` or `MicaAlt` respectively. Use `NoEffect` to clear the request. |
| `blur-effect` on macOS | Map `true`, `"dark"` and `"light"` to `Blur`. The appearance follows the window color scheme. Map `false` and `"none"` to `NoEffect`. |
| `glass-effect`, `glass-tint-color`, `glass-corner-radius` | Map regular and clear glass to `LiquidGlass` and `LiquidGlassClear`. Use `effectTint` and `effectCornerRadius` for the material. Use `NoEffect` to disable it. |
| `dwm-border-color` | Set `borderColor`. Set `inactiveBorderColor` only for a different inactive color. A default-constructed `QColor` clears the color override. |
| `no-system-menu` | Invert the old flag with `setSystemMenuEnabled(!noSystemMenu)`. Explicit `showSystemMenu()` calls remain available. |
| `no-system-buttons` | Invert the old flag with `setNativeButtonsVisible(!noSystemButtons)`. The setting applies to native macOS buttons. |
| `dark-mode` | Use the application color scheme. A change through `QStyleHints` affects the application as a whole. |
| `extra-margins`, `window-rect`, `border-thickness`, `title-bar-height` | Remove native frame calculations based on these keys. Size the custom title bar through the layout. `borderWidth` controls only the client-side border in device-independent pixels. |
| `win10-border-needed`, `windows-system-border-enabled` | Remove duplicate top-border painting. Use `QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)` only to inspect the build setting. |

### Effect requests and fallback

Replace tests of the return value of `setWindowAttribute()` with separate checks for capability and actual state. `WindowChrome::isEffectSupported()` reports backend support. `effect()` returns the request. `activeEffect()` returns the last confirmed state. A request made before native window creation can take effect later. If Windows cannot remove an old effect, the active effect can still be the old value.

For Widgets, set `Qt::WA_TranslucentBackground` before creating the native window if the backdrop requires transparency. For Quick, call `QQuickWindow::setDefaultAlphaBuffer(true)` before constructing the application object. Keep the window color transparent and bind a separate opaque background to the active effect. The following example displays a solid background if Mica is unavailable.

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

### Theme and platform helpers

| 1.x interface | 2.0 change |
|---|---|
| `StyleAgent::systemTheme()`, `systemThemeChanged` | Read `QGuiApplication::styleHints()->colorScheme()` and observe `QStyleHints::colorSchemeChanged`. Handle `Qt::ColorScheme::Unknown`. A light or dark scheme alone cannot identify the old `HighContrast` state. |
| `StyleAgent::systemAccentColor()`, `systemAccentColorChanged` | Read `QGuiApplication::palette().color(QPalette::Accent)` and refresh on palette changes. The application palette can override the system color. |
| `showSystemMenu(pos)` | Call `chrome->showSystemMenu(globalPos)` with global coordinates in device-independent pixels. Check `WindowChrome::isFeatureSupported(WindowChrome::SystemMenu)` before offering the command. |
| `centralize()`, `raise()` | Center the frame within the target screen's `availableGeometry()`. Use the host's `raise()` for stacking. Request activation separately if required. The window manager can restrict placement and activation. |
| `qwindowkit_windows.h`, `qwindowkit_linux.h`, `qwindowkit_x11.h`, `qwindowkit_wayland.h` | Remove these includes. Use the public capability queries for QWindowKit behavior and Qt APIs for platform information. Private QWindowKit headers are outside the installed API. |
| `QT_NATIVE_EVENT_RESULT_TYPE`, `QT_ENTER_EVENT_TYPE` | Use `qintptr` and `QEnterEvent` in Qt 6 event handler signatures. Preserve the pointer indirection required by each override. |

To force a dark scheme, use `QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark)`. Call `unsetColorScheme()` on the same object to follow the system again. Use `windowCornerPreference` for Windows 11 window corners. The glass radius applies to the macOS material.

## Verification checklist

| Check | Expected result and corrective action |
|---|---|
| Clean launch from the deployment directory | The application loads the selected 2.0 modules without 1.x paths. If QML reports an unknown type, check the import version, Quick linkage and static resource initializers. |
| Caption and input | Drag the empty caption, edit text and open menus. Only the caption moves the window. If a control starts a drag, inspect its explicit and inherited roles. |
| Button activation | Maximize and restore with separate clicks. Test keyboard and accessibility activation. Check for duplicate connections if a single click performs both actions. Verify that rejecting a close request leaves the window open. |
| Lifetime and multiple windows | Disable and reenable the chrome with `setEnabled()`. Verify restoration of the native frame while disabled and reapplication of saved settings after reattachment. Check each window independently after native handle recreation. |
| Appearance | Check active and inactive borders, light and dark palettes, and an unsupported effect. If the window becomes transparent, inspect the opaque fallback and `activeEffect`. |
| Native behavior | On Windows 11 check the maximize hint and Snap Layouts. On macOS check native button placement before and after full screen. On X11 and Wayland check dragging, resizing and the system menu under the target window manager or compositor. |
