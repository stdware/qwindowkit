<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Development Guide

**Language:** English | [简体中文](./Development.zh-CN.md)

This guide defines implementation conventions and explains architectural constraints. [Repository rules](../AGENTS.md) govern collaboration, review and documentation. For application configuration and integration, see the [user manual](./UserManual.md).

## Project Structure

| Directory | Contents |
|---|---|
| `src/core` | QWKCore: `WindowChrome`, its private implementation and the settings snapshot |
| `src/core/backends` | One platform backend per platform, the backend registry and the caption input of the Qt-based backends |
| `src/core/kernel` | The native and shared event dispatchers that the backends derive from |
| `src/core/shared` | Window movement, border rendering support and platform utilities |
| `src/widgets` | QWKWidgets: `WidgetChrome` and `TitleBar` |
| `src/quick` | QWKQuick: `QuickChrome`, the attached type `WindowChrome`, and the QML types `TitleBar` and `WindowButton`, independent of `src/widgets` |
| `src/designer` | The Qt Designer plugin of `TitleBar` |
| `cmake` | Build functions, one feature per file |
| `share` | Initialization sources, qmake module template and feature, MSBuild template, xmake rule and Meson subproject for consumers |
| `examples` | Runnable examples, which use their own `qwk_add_example` instead of the build functions of `src/` |
| `tests` | Tests, described in "Tests" |
| `LICENSES` | License texts of the code from which parts of QWindowKit derive |
| `docs` | User manual, migration guide, development guide, open checks and translations |

The [module manifest](../src/modules.json) defines library file lists, platform groups, base modules, direct Qt dependencies, feature switches, versions, UI module selection, example directories and initialization sources. CMake and native qmake read the same data. The `qmake/` directory contains the shared rules for the native qmake build. The `vcpkg-overlay/` directory contains the local port.

## Architecture

### Components

| Component | Location | Responsibility |
|---|---|---|
| `WindowChrome` | `src/core/windowchrome.h` | Public object of one window: the settings, the hit test function and the queries of the platform capabilities |
| `WindowChromePrivate` | `src/core/windowchrome_p.h` | Host interface and component coordination |
| `ChromeAttachment` | `src/core/chromeattachment_p.h` | Host window, native handle, required flags and lifetime of the backend and drawn border |
| `WindowChromeWatcher` | `src/core/windowchromewatcher_p.h` | Host and window event routing, per-event hit tests and attachment-scoped `ButtonInput` |
| `TitleBarButton` | `src/core/titlebarbutton_p.h` | Button identity, order, labels, default dimensions, native button replacement, decoration hints, visibility, availability and checked state |
| `DrawnBorder` | `src/core/shared/drawnborder_p.h` | Border color selection and update order for the Widgets and Quick renderers |
| `ChromeButtonActions` | `src/core/chromebuttonactions_p.h` | Button handlers, default actions and maximization criteria |
| `QuickRoleRegistry` | `src/quick/quickchrome_p.h` | Role registration order and native button area observers |
| `QuickChromeBinding` | `src/quick/quickchromeattached_p_p.h` | Window association and signal connections of attached objects |
| `Win32CaptionInput` | `src/core/backends/win32frame_p.h` | Non-client mouse input, hit state and Snap Layout |
| `Win32NonClientFrame` | `src/core/backends/win32frame_p.h` | Client geometry and window style messages |
| `Win32SystemMenu` | `src/core/backends/win32frame_p.h` | Icon interaction, system menu and scoped mouse hook |
| `Win32FrameAppearance` | `src/core/backends/win32frame_p.h` | Border color, corner preference and dark frame |
| `Win32DwmApi` | `src/core/backends/win32dwmapi_p.h` | Replaceable DWM operations |
| `ChromeSettings` | `src/core/chromesettings_p.h` | Implicitly shared snapshot of the settings. `differences()` reports the changed fields to the backend |
| `PlatformBackend` | `src/core/backends/platformbackend_p.h` | Native side of one window chrome. `attach()` applies all settings to a new native window, and `detach()` restores the native state |
| `BackendRegistry` | `src/core/backends/backendregistry_p.h` | Selection of the backend descriptor for the platform plugin. Tests use `BackendOverride` to replace the selection within a scope. Each backend retains its name and feature query independently of the descriptor lifetime. |
| `CaptionInputFilter` | `src/core/backends/captioninputfilter_p.h` | Moving, double-click maximization, the system menu and the emulated resize border with Qt events, shared by the Qt, X11, Wayland and Cocoa backends |
| `WidgetChromePrivate` | `src/widgets/widgetchrome_p.h` | Host of a top-level `QWidget`: hit tests through `childAt()`, the cursor, the window flags and the platform components of Widgets |
| `QuickChromePrivate` | `src/quick/quickchrome_p.h` | Host of a `QQuickWindow`: hit tests over the visual tree, and the platform components of Qt Quick |
| `QuickChromeAttached` | `src/quick/quickchromeattached_p.h` | Attached properties and invokable methods of the QML type `WindowChrome` |
| `QuickChromeAttachedPrivate` | `src/quick/quickchromeattached_p_p.h` | Target, item role, pending assignments and window binding of an attached object |
| `QuickAreaTracker` | `src/quick/quickareatracker_p.h` | Observer of the scene geometry of the item with the role `NativeButtonArea` |

| Platform | Backend |
|---|---|
| Windows | `Win32Backend` in `win32backend.cpp`, with `Win32WindowProcHook`, `Win32FrameMargins`, `Win32WindowEffects` and `Win32FrameRestoration` |
| macOS | `CocoaBackend` in `cocoabackend.mm`, with `NSWindowProxy`, `CocoaSystemButtons`, `CocoaWindowEffects`, `CocoaGlassEffect` and `CocoaProcessHooks` |
| Linux X11 | `X11Backend` in `x11backend.cpp`, derived from `QtBackend` |
| Linux Wayland | `WaylandBackend` in `waylandbackend.cpp`, derived from `QtBackend` |
| Other platform plugins | `QtBackend` in `qtbackend.cpp`, with Qt alone |

### Ownership and Lifetime

The host owns its chrome as a direct child. `WindowChrome::find()` searches these children. The UI modules register host resolvers through `WindowChromePrivate::registerHostResolver()` at library initialization. A `QQuickWindow` resolves to `QuickChrome`. For a widget window, the Widgets resolver matches the handle against `QApplication::topLevelWidgets()` because Qt does not export the `QWidgetWindow` meta-object.

The factory guards the public object before initialization and returns null if a callback destroys it. An empty host resolution permits another resolver. A recognized host with a null result ends the lookup. The previous lookup could return a dangling pointer or create a second chrome after deletion during attachment.

The CMake, qmake, MSBuild, xmake and Meson integrations compile the same module references into the consumer. A link to a shared library previously did not guarantee its loading, and a link to a static library could discard the resolver or the QML registrar. Tests for both cases omit C++ references to the corresponding module. Core retains no dependency on either UI module.

An enabled chrome owns a backend. Native attachment additionally requires a live native surface. The `detached()` path releases native hooks on every detachment. It restores the frame only if `shouldRestoreNativeState()` permits restoration. Restoring the frame during surface or host destruction causes flicker. Widgets checks `QWidgetData::in_destructor` because QObject destruction notifications arrive after the derived destructors.

`PlatformBackend::generation()` advances on attachment and detachment. The predicate returned by `attachmentGuard()` checks the lifetime, generation and native handle. A caller that makes a native call which can reenter the window chrome compares the generation before and after the call, because a native callback can detach the backend and attach it to a new native window. `destroyBackend()` moves the backend out of its member before the detachment, so that a reentrant `sync()` during the detachment does not use it.

### Window Flags

A backend declares the window flags that its windows require with `requiredFlags()`: `Qt::FramelessWindowHint` for the Qt-based backends, `Qt::ExpandedClientAreaHint` and `Qt::NoTitleBarBackgroundHint` for the Cocoa backend, and none for the Windows backend. The host adds the missing flags when the backend is created, adds them again at every `QEvent::Show` of the host, and removes only the flags that it added when the backend is destroyed. The show event is the convergence point because an application can assign the flags after the window chrome, for example through the `flags` property in QML, and `QWindow::flagsChanged` exists only since Qt 6.10. A widget receives its show event before its `QWindow` is shown, therefore the show event of the host precedes the native show for every kind of host. Since Qt 6.10, a `QWindow` host and a Qt Quick host also converge at every `QWindow::flagsChanged`, so that a visible window regains the required flags at once after the application changes its flags. A widget host does not use the signal, because `QWidget::setWindowFlags()` writes the flags of the `QWindow` while it reparents the widget and stores the flags of the widget only afterwards, which would overwrite flags written in between. Before Qt 6.10, `QWindow::setFlags()` emits no signal and sends no event, therefore a visible `QWindow` host regains the flags at its next show. `WidgetChromePrivate::setHostFlags()` uses `QWidget::overrideWindowFlags()` and `QWindow::setFlags()` for a widget with a native window, because `QWidget::setWindowFlags()` hides a visible window.

### Settings and Replay

The private list `QWK_CHROME_PROPERTIES` defines property types, accessors and notification order. Each writable property also specifies a default value and a unique field mask. Snapshot storage, comparisons, application of pending values and QML forwarding use this list. Public declarations remain explicit for documentation. The Quick tests compare the two meta-objects and exercise every writable property with independent values.

`updateSettings()` compares the new snapshot with the stored `ChromeSettings`. An empty difference produces no notifications. An `enabled` change triggers `sync()`. Otherwise, an attached backend receives a snapshot and the changed field mask. Only then does the surviving chrome emit notifications using the current values, including any reentrant updates. Each new attachment applies the full snapshot. The active effect can therefore change before the requested effect's notification.

Typed properties permit QML access and compile-time checking in C++. Free platform functions would be inaccessible from QML. The string keys and `QVariant` values of 1.x deferred type errors to runtime and required explicit ordering of mutually exclusive effects during replay.

### Hit Tests

`WindowChromePrivate::roleAt()` applies the hit test function first, then the roles of the items through the virtual function `itemRoleAt()`, and returns `Interactive` if neither provides a role. `NativeButtonArea` never takes part, therefore the role of its ancestor applies.

Widgets store the role in the dynamic property `qwkChromeRole`, which Qt Designer sets as well. The hit test calls `QWidget::childAt()`, which returns the deepest visible child at the point and applies the geometry, the masks and `Qt::WA_TransparentForMouseEvents` in the same way as the mouse input of Qt, and then walks the parent chain to the first enabled widget with a role. The roles therefore need no registration, and a widget can receive its role before it joins the window.

Qt Quick stores each role on its attached object. A hit test first excludes points outside every registered role, then visits the visual tree in reverse paint order. Children with a negative z value follow their parent in the search. The previous role-only search allowed a click through a covering `MouseArea` to close the window. `acceptsPress()` checks the actual mouse buttons of the item and individual enabled pointer handlers because aggregate button flags can survive disabling a handler. `MouseArea.enabled` can differ from `QQuickItem::isEnabled()`. A receiver inside a system button implements the button unless it declares its own role.

The containment test maps the point through the inverse of `itemTransform()` and calls `contains()`, which applies the containment mask. A clipping ancestor limits its descendants by its bounds and not by `contains()`, as the input delivery of Qt Quick does: Qt 6.11 and later use `QQuickItemPrivate::eventHandlingBounds()`, the rectangle of the item enlarged by the largest margin of its pointer handlers, and earlier versions use `QQuickItem::clipRect()`. An earlier implementation tested the clipping ancestors with `contains()`, therefore the containment mask of a clipping ancestor removed parts of its children that Qt delivers input to. A culled item and its descendants take no part, because the delivery skips them.

A closed `Drawer` can keep the Qt Quick Controls overlay visible for edge gestures. The overlay can deliver a press directly to the scene and consume the event before an earlier window filter receives it. The previous hit test also treated the empty overlay as an interactive item because it accepts all mouse buttons. The hit test now ignores only the button mask of a `QQuickOverlay` without visual children. Pointer handlers and popups still participate in hit testing.

While Quick windows have window chrome, a single application event filter forwards mouse presses, releases, double clicks and moves to the corresponding `WindowChromeWatcher` before window filters run. The window filter skips these events for the registered target to prevent duplicate delivery. Widgets and plain windows retain window-level delivery.

### System Buttons

The `TitleBarButton` table defines the button roles, object names, decoration hints and translatable labels. Both frontends use the table order. Quick assigns each button an explicit QObject parent through `createObject()` because delegates of a `Repeater` were absent from the QObject tree searched by `findChild()`. Both modules use the translation context `QWK::TitleBar`.

`WindowChromeWatcher` forwards unconsumed mouse button events to `ButtonInput::handle()`. A left press and release on the same system button role queue one activation. A press consumed for a move or resize cannot activate a button. Queuing prevents an action from destroying the receiver during event delivery. For chrome-managed `WindowIcon` events, a timer distinguishes a single click from a double-click.

Each native attachment has its own `ButtonInput` instance. Its destruction cancels the press, timer and queued activations. Queuing on the chrome previously delivered stale clicks after disabling and re-enabling it. A move without the left mouse button ends a drag even if the window manager consumed the release.

Recognize actions at the window level because custom roles can come from a hit test or an item without a click signal. Binding actions only in `TitleBar` would exclude both cases. On Windows the default `WindowIcon` hit maps to `HTSYSMENU`. The native menu opens on press. A custom icon handler changes the native hit to `Interactive` so the chrome receives the button events.

Widgets distinguishes the click emitted during `QToolButton::mouseReleaseEvent()` from keyboard, accessibility and API clicks. The previous queued release marker suppressed a subsequent programmatic click if the release produced no click. Quick queues keyboard and accessibility clicks before emitting `clicked()`, so disabling the chrome from a signal handler cancels them. The shared decoration rules determine visibility. The availability of the maximize button also depends on constraints, full screen state and any custom handler.

`Close` and the `WindowIcon` double-click action use `QWindowSystemInterface::handleCloseEvent()`. Calling `QWindow::close()` caused `QWidgetWindow` to send a non-spontaneous close event. With Qt help support, `Help` uses `QWindowSystemInterface::handleEnterWhatsThisEvent()`. `StayOnTop` uses `setHostFlags()` to avoid hiding or recreating the window.

### Window Border

The window chrome owns the `DrawnBorder` component for the lifetime of the backend. Core observes border settings and native window changes. Widgets and Quick provide the rendering surfaces. A geometry notification can change the settings during rendering. A nested render previously allowed the outer render to restore a stale color. The component repeats the update with the latest settings before reporting visibility.

On Windows 11, the Win32 backend applies `windowCornerPreference` through `DwmSetWindowAttribute(DWMWA_WINDOW_CORNER_PREFERENCE)` independently of the system border. The public values match `DWM_WINDOW_CORNER_PREFERENCE`. Microsoft documents only the setter for this attribute. The backend therefore skips the initial default and records a successful override per HWND. Resetting the preference or detaching from a live window restores `DWMWCP_DEFAULT` only after such an override.

`PlatformBackend::hasSystemBorder()` reports whether the windows of a backend keep a border of the system: the Cocoa backend always, the Windows backend with `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS`, and the frameless Qt backend never. On Windows with the system border, `Win32Backend` writes `DWMWA_BORDER_COLOR` in `applySettings()` and again at `WM_ACTIVATE`, because DWM keeps one color, which the activation state selects. A window without a system border receives a drawn border from its module. `DrawnBorder::colorFor()` holds the rule for both modules: the color of the activation state if the backend exists without a system border, the window is neither maximized nor in full screen, and the width is greater than 0.

`WidgetDrawnBorder` keeps a child widget above the other children, which a top-level widget requires, because the window paints below its children. The child has `Qt::WA_TransparentForMouseEvents`, which also excludes it from `QWidget::childAt()` and therefore from the hit test, and is raised again from the event loop after every `ChildAdded` and `ChildPolished`. `QuickDrawnBorder` places a transparent `QQuickRectangle` with the highest z value in the content item. Its border preserves fractional widths with `pixelAligned` disabled. The Qt Quick hit test considers only items with a role, therefore the item takes no part. Painting the border in the paint event of the window was rejected, because the children of the window paint over it.

On Windows 11, the DWM outline previously covered the outer client pixels even without system borders. The module reports the visibility of the drawn border through `PlatformBackend::setDrawnBorderVisible()`. Only a visible drawn border requires `DWMWA_COLOR_NONE`. Hiding the border or detaching from a live HWND restores `DWMWA_COLOR_DEFAULT`. A plain `QWindow` has no drawn border.

Four straight strips previously left gaps inside the rounded DWM clip. The widget uses the odd-even fill of two rounded rectangles. The Quick item uses its native rectangle border. The Win32 radius in Qt coordinates is the Windows radius (8 for default and rounded, 4 for small rounded) multiplied by the window DPI and divided by 96 and the Qt device pixel ratio. The calculation uses the last successful preference on the current HWND. Square corners, snapped windows and other backends use a radius of 0.

### Platform Notes

The Windows backend keeps its own window procedure and does not use `Qt::ExpandedClientAreaHint`. With Qt 6.12.1, the hint creates a separate layered title bar window with fixed right-aligned buttons, a fixed hit test and synthesized mouse events, which cannot host the title bar of the application. Qt sets the dark frame of DWM according to `QStyleHints::colorScheme()`, together with the palette and the flags of the window, and refreshes it when the color scheme changes. After a change of the accent color, Windows draws the frame as if the dark frame were disabled, until the attribute is written again, and Qt does not write it in that case. `Win32FrameAppearance::reapplyDarkFrame()` therefore writes an enabled dark frame again after `WM_THEMECHANGED`, `WM_SYSCOLORCHANGE` and `WM_DWMCOLORIZATIONCOLORCHANGED`. An earlier implementation computed the value from the color scheme alone, which differs from the decision of Qt for a light palette and for a frameless window. The function reads the attribute instead and writes only an enabled value. The menu theme of the process follows the color scheme through `SetPreferredAppMode()`. `Win32Backend` implements `Windows10Border`, which the border components of the modules find with `qobject_cast`, so that the tests replace the border with a backend of their own.

`Win32HitTest` calculates resize edges, corners, button codes and constrained results in physical client coordinates. `Win32NonClientFrame` handles the native queries, `DefWindowProcW` dispatch and attachment checks. `Win32CaptionInput` records the hit history. The outer native frame and an inner drawn border require different results for a blocked axis.

For a normal window, attachment and detachment preserve the native client size and the origin of the outer rectangle. Keeping the outer size previously changed the client height by the caption height. Without system borders, the previous frame margins in `QWindowsWindow::getSizeHints()` also prevented the resize of a fixed window. Qt updates the margins after `WM_NCCALCSIZE`. The frame conversion therefore uses `SWP_NOSENDCHANGING` to avoid a size check against the old margins.

In Qt 6.12.1, `QWindowsWindow::setWindowFlags_sys()` rebuilds the native style before the change of the Z order. This previously restored `WS_SYSMENU` or removed the default caption and button styles of a Quick window. During the default `StayOnTop` action, `Win32Backend` preserves the frame bits in `WM_STYLECHANGING` until `QWindow` stores the new flags. Further flag changes from a handler of `flagsChanged` therefore retain their normal effect.

The Cocoa backend relies on Qt for the full-size content view and the transparent title bar. Qt maps `Qt::ExpandedClientAreaHint` to `NSWindowStyleMaskFullSizeContentView` and `Qt::NoTitleBarBackgroundHint` to `titlebarAppearsTransparent`, and writes both again at every change of the window flags. Qt never hides the title text, therefore `NSWindowProxy` sets `titleVisibility` itself and shows the title in full screen mode. `QNSView` answers `mouseDownCanMoveWindow` with NO only for an opaque window and with YES for a translucent window, which every effect requires, therefore `CocoaProcessHooks` replaces this one method while a Cocoa backend exists.

The Qt Widgets host on macOS disables `Qt::WA_ContentsMarginsRespectsSafeArea` on the window explicitly. Qt 6.10 and later set the attribute only on top-level widgets in `QWidget::create()`, unless it was set explicitly, and an earlier implementation that cleared the attribute before the native window existed lost the change at the creation. Qt 6.9 sets the attribute on every widget, therefore the handler also clears it on the descendants under `#if QT_VERSION < QT_VERSION_CHECK(6, 10, 0)`. The branch for Qt 6.9 ran in the suite of `tests/cocoa/` with Qt 6.9.3.

## Build System

### Build entry points

The [root CMake project](../CMakeLists.txt) defines build options and includes the build functions. [ConfigureQt.cmake](../cmake/ConfigureQt.cmake) locates Qt in the common parent directory of all targets, resolves inherited dependencies from the module manifest and restricts installed packages to the Qt minor version of the build. The private Qt interfaces used by the libraries can change across minor versions. [src/conf.cmake](../src/conf.cmake) defines library build and installation paths. Scope `qt6_standard_project_setup()` to the library and example source directories to preserve the parent's Qt policies.

CMake and native qmake share the [integration metadata template](../share/integration.ini.in). Each build system supplies paths, library names and compile definitions for the enabled modules. Both source builds and installed consumers use the [build mode mapping](../share/configurations.ini) for xmake and Meson.

| Entry point | Implementation constraint |
|---|---|
| CMake | Build-tree and installed targets propagate module initialization sources through separate interface paths. Derive installed consumer metadata from the enabled targets and relative install directories. |
| Native qmake | Each library generates forwarding headers through `qmake/headers.pri`. Core generates installation metadata through `qmake/install.pri`. Quick passes the Core metatypes to `qmltyperegistrar`. Static consumers compile `quickresource.cpp` to retain the combined QML resource. |
| MSBuild | The Visual Studio generator produces the project graph. Each installed configuration imports exact link names and initialization sources. Treat `Default` as an unspecified language standard to avoid pre-C++20 compilation. |
| xmake and Meson | Both use CMake with Ninja for production targets. Meson clears `DESTDIR` when passing the staged prefix to avoid applying it twice. |
| CPack and vcpkg | The standalone archive uses CMake installation rules. The port separates Debug and Release libraries and omits integrations that assume one library directory. |

The `base` field identifies the immediate QWindowKit dependency. Each module declares only additional Qt libraries in `qt` and additional private header dependencies in `private`. Resolve bases before their dependents for compilation and reverse the order for static linking. CMake and native qmake generate installed descriptors from the [same template](../share/qmake/qt_lib.pri.in). The previous handwritten Quick descriptor omitted the direct Qt Qml dependency.

For commands, build options and consumer examples, see [Building and Installing](./UserManual.md#building-and-installing).

### Organization of CMake Functions

Place each reusable build feature in a separate file under `cmake/`. Include it explicitly from the root `CMakeLists.txt`. Installed consumers use the exported targets and package configuration.

Library module files declare targets and use the shared functions. Keep function and macro definitions outside `src/CMakeLists.txt` and the module build files.

### Generated Files

Preserve timestamps for unchanged generated files. For bulk header generation, compare existing content before writing. Replacing entire directories invalidates independent outputs and triggers unnecessary compilation.

The [documentation target](../cmake/AddDoxygenDocs.cmake) evaluates target include paths and definitions in the C++ language context. Evaluating these properties for RC as well produced conflicting Doxyfiles for the same configuration. The [reference index](./doxygen/Reference.md) links only pages included in the reference build. Keep image basenames unique across the Doxygen image search paths.

### CMake File Header

After the copyright and SPDX lines, document the call syntax, defaults, constraints, side effects and dependencies in a bracket comment. See [AddWinRC.cmake](../cmake/AddWinRC.cmake) for the format.

### Argument Parsing

Before `cmake_parse_arguments`, three lines `set(options ...)`, `set(oneValueArgs ...)`, and `set(multiValueArgs ...)` declare the keywords, which are then passed as `"${options}" "${oneValueArgs}" "${multiValueArgs}"`. The rule applies to both functions and macros. The prefix is always `FUNC`. A non-empty `FUNC_UNPARSED_ARGUMENTS` is rejected with `FATAL_ERROR`, and a missing required argument is reported in the same way. The reason is given in the entry about `cmake_parse_arguments` in "Known Issues". The functions that describe a binary, `qwk_add_win_rc()`, `qwk_add_win_manifest()` and `qwk_add_mac_bundle()`, parse their arguments and apply the defaults through `qwk_parse_application_info()`, and the Windows functions pad the version through `qwk_get_four_part_version()`.

### Options and Assignments

Options are defined in the root `CMakeLists.txt` with the `QWINDOWKIT_` prefix. Default values must preserve the existing behavior of a configuration without any arguments.

A function and a non-obvious assignment carry a comment above them that states their purpose and the reason why the default value is not used. Every explicit assignment in `src/conf.cmake` has a reason in its comment, which must be read before the assignment is removed.

Variable expansions used as arguments are quoted. Paths written to disk at configure time contain no generator expressions. `qwk_link_qt_private` does not call `find_package`. Checks test the platform instead of the compiler. The reasons are given in "Known Issues".

### Compiler and Linker Flags

[ConfigureBuildFlags.cmake](../cmake/ConfigureBuildFlags.cmake) defines the target selection, configuration filters and compiler and linker options. Apply these settings after all subdirectories have created their targets. Keep project diagnostics private. Consumers inherit interface requirements such as the language standard and static library definitions.

- Restrict compiler options to their source languages. Applying C++ flags to Windows resource compilation can break the resource compiler.
- Distinguish the platform ABI from compiler option syntax. Clang targeting the MSVC ABI with a GNU-style driver still links through the Windows linker.
- Identical code folding can give separate functions the same address. Do not rely on function addresses as unique identifiers across unrelated functions.
- The deprecation threshold in the module manifest controls the Qt declarations available to project sources. Keep the threshold consistent with the supported Qt range.
- MSVC 19.52 reports C4702 for unreachable fallback code in Qt 6.12.1 templates even with `/external:W0`. The diagnostic occurs in Debug compilation and during link-time code generation. The private option `/wd4702` disables this diagnostic for the project targets with this compiler version, including the project sources.
- MSVC 19.52 reports C5240 in `qarraydata.h` of Qt 6.11.0. The qmake and MSBuild consumer tests classify the Qt include directory as external, as in the CMake build. QWindowKit headers and consumer sources retain the project warning level.
- On macOS, the dead code elimination consists of `-Wl,-dead_strip` alone, because the Mach-O linker removes unreferenced symbols without separate sections. A Clang with the GNU command line that targets the MSVC ABI receives `-Wl,/OPT:REF` instead of `-Wl,--gc-sections`, because it links with lld-link.
- Static libraries and object libraries receive no link-time optimization, because an installed archive or object file that contains the intermediate code of the optimizer can only be linked by the same compiler version. The dead code flags are restricted to the same target types.
- `check_ipo_supported` checks at configure time whether the compiler and the linker support link-time optimization. If the check fails, the configuration reports the reason and continues without link-time optimization. The MinGW GCC 15.1 LTO plugin cannot read the big COFF objects selected by Qt for QML type registration. The previous link failed with an undefined `qml_register_types_QWindowKit()`. Only configurations with link-time optimization use standard COFF for these sources. MinGW GCC uses a single LTO partition because the local toolchain ran multiple LTRANS jobs serially with a diagnostic.
- The flags depend on the command-line syntax instead of the platform, therefore the function tests `MSVC`, which CMake sets for every compiler with the command line of cl, including clang-cl. This is the exception to the rule that checks test the platform.
- The linker strips the binaries of Release and MinSizeRel on Unix platforms, instead of `cmake --install --strip`, so that the build tree and every installation contain the same binaries and the signature that the Mach-O linker writes stays valid. `--strip-all` keeps the dynamic symbol table of an ELF file, and `-x` keeps the exported symbols of a Mach-O file. Static libraries keep their symbols, because a consumer links against them. Debug and RelWithDebInfo keep their debug information, which CI moves into separate files when it packages an artifact. MinGW startup objects previously contributed DWARF to Release and MinSizeRel. The linker removes this information with `--strip-debug`.
- A static library compiled by MSVC receives a compiler program database named after the library file, in the output directory of the library. An object library, such as the QML resources of a static QWKQuick, receives one named after the target in the same directory. CMake leaves the default name and directory of the compiler program database unspecified, and the debug information of a static library or an object library cannot be located in the build tree without the setting. `COMPILE_PDB_NAME` accepts generator expressions only since CMake 4.1, therefore the debug postfix is set for each configuration through `COMPILE_PDB_NAME_<CONFIG>`. With clang-cl, even `/Zi` embeds CodeView symbols and types in object files. Archives and resource objects require no compiler program database.
- On macOS, `src/conf.cmake` sets `CMAKE_OSX_DEPLOYMENT_TARGET` to `QT_SUPPORTED_MIN_MACOS_VERSION` of Qt if the caller sets no deployment target, as qt-cmake does. A plain `find_package()` of Qt leaves the deployment target at the version of the SDK, and the libraries then run only on that version of macOS. The linker of the qmake consumer test, which targets the version of the mkspec of Qt, reports the mismatch with a warning.
- The include directories of the imported Qt targets are system directories, and the fallback private header directories of `qwk_link_qt_private` are added as system directories as well, so that warnings inside the Qt headers are not reported as errors.

The install RPATH locates the libraries in `CMAKE_INSTALL_LIBDIR` relative to the binary, so that an installed tree can be moved. A shared library receives `$ORIGIN` on ELF platforms and `@loader_path` on macOS, because the libraries of the project are installed in one directory. An executable receives the path from `CMAKE_INSTALL_BINDIR` to `CMAKE_INSTALL_LIBDIR`, and an executable in a macOS application bundle the path from `Contents/MacOS`. The install RPATH contains no Qt directory, because the location of Qt on the target machine is unknown at build time. A `CMAKE_INSTALL_RPATH` defined by a parent project or in the cache takes precedence. The build tree keeps the absolute build RPATH of CMake.

Use `$<CONFIG>` for configuration-dependent target settings. Omit generator expressions from base output directories so multi-configuration generators append the configuration name.

The settings are target properties and target options instead of global variables and global flags in the root `CMakeLists.txt`, so that a parent project that adds QWindowKit as a subdirectory keeps its own settings. The root `CMakeLists.txt` sets the library name conventions and the default build type. The Visual Studio flag table requires the uppercase `/MANIFEST:NO` spelling. The later `/MANIFEST` of `qwk_add_win_manifest` enables the custom manifest of an executable. Passing the manifest only as a linker option previously left Qt unaware of the existing manifest and created conflicting assembly identities. The manifest is now a target source.

The visibility presets are set for C, C++, Objective-C, and Objective-C++. On Apple platforms, the root `CMakeLists.txt` enables the OBJCXX language, because the `.mm` sources are Objective-C++. Without the language, CMake compiles the `.mm` sources with the C++ rules, and an `enable_language(OBJCXX)` of a parent project would change their compilation. MSVC exports only symbols marked with `__declspec(dllexport)`. MinGW receives `-fvisibility=hidden` and `-fno-keep-inline-dllexport`, and its linker exports only the marked symbols if at least one symbol is marked. A symbol is exported only through the export macros described in "Export Macros".

### Install Layout

Derive all consumer paths from the [install layout](./UserManual.md#installed-files). The [package checks](../tests/buildsystems/package/README.md) cover header visibility and component resolution.

A shared library carries the version of the project and the major version as its SONAME, such as `libQWKCore.so.2` on ELF platforms and `libQWKCore.2.dylib` on macOS, with links from the unversioned name, which the `-l` options of the qmake files and the CMake package resolve. The names of the DLLs on Windows contain no version. `.github/scripts/package.py` skips the links when it separates the debug information.

## C++

### General

- The namespace is `QWK`.
- Use the Qt and C++ baseline in [Requirements](./UserManual.md#requirements). Avoid compatibility branches for unsupported versions.
- Each class has one responsibility. A class that coordinates several concerns, such as a backend or the private class of a window chrome, holds them as separate components instead of implementing them inline.
- Headers begin with `#pragma once` after the copyright and file comments instead of an include guard macro. MSVC, Clang and GCC support the directive, and a guard macro must otherwise be kept unique by hand. `qwk_generate_config_header()` writes the directive into the generated `qwkconfig.h` as well.
- Platform-specific implementations reside in their own files instead of accumulating `#ifdef` blocks in one file. Small components shared across platforms reside in `src/core/shared/`.
- The [clang-format configuration](../.clang-format) defines formatting.
- Text in `const char *` and `std::string` uses UTF-8. Decode it with `QString::fromUtf8()` and encode it with `QString::toUtf8()`. A temporary pointer from `qUtf8Printable()` is valid only until the end of the full expression. Keep binary data in `QByteArray`.
- Use `u"..."_s` for `QString`, `u"..."` for `QStringView` or direct comparisons, and `"..."_ba` for `QByteArray`. Place `using namespace Qt::StringLiterals;` after the includes in a source file. In a header, limit the directive to the function body that uses the operators to preserve the namespace scope of including files.
- A parameter or a variable that an implementation ignores, or that some platforms or configurations do not use, is declared `[[maybe_unused]]`. `Q_UNUSED` is not used, because the attribute belongs to the declaration and remains correct if a later change uses the name.
- A function whose return value is its only purpose, such as a getter, a query, a conversion and a comparison operator, is declared `[[nodiscard]]`, also in the public headers. A function that the caller may also call for its side effect is not marked, such as `of()`, which creates the window chrome, an event filter and a factory whose result the parent owns. The attribute precedes the export macro and the other specifiers, and follows `Q_INVOKABLE`. C++20 synthesizes `operator!=` from `operator==`, therefore `operator!=` is not defined.
- A branch that runs only after a callback has destroyed an object, such as a failed check of a `QPointer` or of a liveness token after a callback, and a check against a null pointer that a platform passes in rare cases, is marked `[[unlikely]]`. The complementary branch receives no `[[likely]]`, because one hint already determines the likely path. A branch that an invariant excludes ends with `Q_UNREACHABLE()`, or with `Q_UNREACHABLE_RETURN()` if the function requires a value. A `switch` over a public enumeration keeps a `default` label that handles an invalid value, because QML and casts pass arbitrary integers. A `switch` over a private enumeration lists every enumerator without a `default` label, so that `-Wswitch` reports a new enumerator. No function of the project terminates the process or always throws, therefore `[[noreturn]]` has no use.
- The minimum, the maximum, the clamping and the absolute value use `std::min<T>()`, `std::max<T>()`, `std::clamp()` and `std::abs()`. The explicit template argument keeps the macros `min` and `max` of `windows.h` from replacing the calls if a source is compiled without `NOMINMAX`, such as in a unity build of another project, because a function-like macro expands only before a parenthesis. The form `(std::min)()` protects the call as well, but clang-format separates it like a cast. Order the bounds before clamping. The minimum size takes precedence if window size constraints conflict. Qt 6 also requires ordered bounds in `qBound()`.
- The includes form blocks in this order, separated by blank lines: the header of the source file, the Qt headers, the headers of QWindowKit in angle brackets, the C++ standard library, the local headers in quotes, and the platform headers. A platform header that a Qt or QWindowKit header requires, such as the Cocoa headers of `cocoabackend.mm`, precedes the Qt headers. The Qt headers use the CamelCase form for public classes, which is the form for the users of Qt. The lowercase form of the Qt framework checklist applies to the modules of Qt itself.
- A local variable or a data member that receives a value list is initialized with `=`, as in `RECT rect = {};`, because copy-list-initialization rejects explicit constructors and narrowing conversions. An object whose constructor is explicit is initialized directly, as in `QEvent event{QEvent::User};`.
- macOS checks use `Q_OS_MACOS`. Qt 6.12 deprecates `Q_OS_MAC`, and the deprecation warning is an error, because warnings are errors.
- A global static without constructor arguments is declared with `Q_GLOBAL_STATIC_WITH_ARGS(<type>, <name>, ())`, which is the expansion of `Q_GLOBAL_STATIC(<type>, <name>)`. `Q_GLOBAL_STATIC(<type>, <name>)` passes no argument for the variadic parameter of the macro, which Apple Clang 21 reports under `-Wpedantic` as `-Wvariadic-macro-arguments-omitted`.
- Keep window state on its owner. Process-wide registries serve host resolution, backend selection and native hooks. Use `Q_APPLICATION_STATIC` for objects tied to the lifetime of the Qt application, including the Quick mouse filter.
- An identifier used only on some platforms is declared inside the same preprocessor condition as its uses, because `-Wunused` reports the declaration on the other platforms.

### Classes and the Meta-Object System

- Declare a class `final` unless it supports derivation. Public classes and their PImpl classes permit derivation through protected constructors. Leave base classes used in tests extensible.
- Every property is declared with `FINAL`, unless a derived class redefines it. `FINAL` prevents a property of the same name in a derived class from shadowing the property, and lets the QML tools resolve the property at compile time.
- A class that is neither copied nor moved declares `Q_DISABLE_COPY_MOVE`, also if it derives from `QObject`, which disables copying already. A value type such as `ChromeSettings` and an aggregate that is initialized with braces are exempt, because the macro deletes the copy operations and suppresses aggregate initialization. The macro declares constructors and thereby suppresses the implicit default constructor, therefore a class without another constructor declares its default constructor with `= default`.
- A destructor is declared in the class and defined out of line in the source file, also if it is `= default`. Every polymorphic class and every `QObject` declares its destructor, because the implicit destructor of such a class is an inline virtual function. A header without a source file receives one, such as `systemwindow.cpp` and `windows10borderhandler.cpp`. A trivially destructible data type that is not polymorphic, such as `BackendDescriptor` and the tables of dynamically resolved functions, an aggregate of a test and a class template keep the implicit destructor.
- Every class that derives from `QObject` directly or indirectly declares `Q_OBJECT`, and every gadget declares `Q_GADGET`. Without the macro, `metaObject()` reports the base class, and `qobject_cast` and `findChildren()` treat every object of the base class as an object of the class. A class in a source file is followed by the include of the generated `<file>.moc` at the end of the file.
- Every enumeration declares its underlying type, so that a later enumerator cannot change the size of the type. An enumeration of a `QObject` or a gadget, and a bit mask that the code combines with integers, is unscoped as in Qt. Any other enumeration is scoped with `enum class`. The clang-tidy checks `cppcoreguidelines-use-enum-class` and `performance-enum-size` therefore do not apply to the enumerations of the meta-object system, whose values QMetaEnum and QML handle as `int`.
- Every enumeration of a `QObject` or a gadget is registered with `Q_ENUM`. An enumeration whose values are combined declares its flags type with `Q_DECLARE_FLAGS`, registers the flags type with `Q_FLAG`, and declares the operators with `Q_DECLARE_OPERATORS_FOR_FLAGS` after the class.
- Use `Q_DECLARE_METATYPE` for types stored in `QVariant` without automatic metatype support. Connect signals and slots with function pointers. Types resolved by name also require runtime registration. At library initialization, `WindowChrome` enumerations are registered through `QMetaEnum::metaType().registerType()`.

### PImpl

Every exported class of a public header uses PImpl in the form of Qt:

- The root public class of a QWindowKit hierarchy declares `Q_DECLARE_PRIVATE(Class)` and owns a protected `const std::unique_ptr<ClassPrivate> d_ptr`. Define its destructor in the source file with the complete private type.
- A `protected` constructor `Class(ClassPrivate &d, ...)` takes ownership of the private object and sets `d.q_ptr`. The public constructors delegate to it, so that a derived class can provide a derived private class. The constructor is `explicit` if it can be called with one argument.
- A derived public class declares `Q_DECLARE_PRIVATE` for its own private class, which derives from the private class of the base class, and holds no `d_ptr` of its own.
- Declare private implementations in module `_p.h` files. Each declares `Q_DECLARE_PUBLIC(Class)` and disables copying. The root provides a protected `q_ptr` and a virtual destructor. A private `q_ptr` in `TitleBarPrivate` previously prevented access from `Q_DECLARE_PUBLIC` in derived implementations. Derived implementations reuse `q_ptr` and declare their destructors with `override`.
- A private class is a plain class. It is not a `QObject`, and a helper object owned by the private class receives signals or events if a `QObject` is required.
- Keep all other instance data and private helper functions in the private implementation. The public header contains no inline code that accesses the private class.
- The public class holds its own `d_ptr` and does not reuse `QObject::d_ptr`, because a private class derived from `QObjectPrivate` would make the layout of the private classes of QWindowKit depend on the private classes of Qt, which change between minor versions of Qt.
- A public class that derives from `QObject` overrides `event()` out of line and protected, also if it only forwards to the base class, so that a later version can handle events without a change of the binary interface.
- A value type that is copied and changed, such as `ChromeSettings`, holds its data in a `QSharedDataPointer`, so that copies share the data until one of them changes. A setter compares the value through `constData()` before it calls a non-const accessor, because a non-const access detaches the shared data. The definition of `ChromeSettings::Data` and all accessor implementations reside in `chromesettings.cpp` so that other modules have no dependency on the data layout.

Internal classes with no installed interface need no additional PImpl layer. A component such as `ChromeAttachment` borrows the private implementation of its owner through `m_owner`. The final QML attached object `QuickChromeAttached` owns its state through a private `d_ptr`. Its private implementation contains both the pending assignments and the window binding in a single allocation. Use shared data for value semantics only if copies and independent updates require it.

### Export Macros

The export macros are defined in the global header of each module. `qwk_add_library` derives the macro prefix from the uppercase module name. The library target receives `<prefix>_LIBRARY` privately and static targets publish `<prefix>_STATIC`.

| Module | Header | Export macro | Compile definitions |
|---|---|---|---|
| QWKCore | `src/core/qwkglobal.h` | `QWK_CORE_EXPORT` | `QWK_CORE_LIBRARY`, `QWK_CORE_STATIC` |
| QWKWidgets | `src/widgets/qwkwidgetsglobal.h` | `QWK_WIDGETS_EXPORT` | `QWK_WIDGETS_LIBRARY`, `QWK_WIDGETS_STATIC` |
| QWKQuick | `src/quick/qwkquickglobal.h` | `QWK_QUICK_EXPORT` | `QWK_QUICK_LIBRARY`, `QWK_QUICK_STATIC` |

Export the entire class for a public QObject meta-object or for polymorphic use across module boundaries that requires the vtable and type information. Otherwise export only the members needed by other modules or tests. Keep private implementation classes local unless a different library needs their symbols. Both UI modules derive from `Windows10BorderHandler`. A single exported implementation in Core avoids duplicate definitions in static builds.

### Private Headers

Name private headers with the `_p.h` suffix. Cross-module users and tests include them through `<module>/private/` forwarding headers in the build tree. Exported private symbols such as `WindowChromePrivate` and `PlatformBackend` have no public compatibility guarantee.

### Compile-Time Switches

Define each exported feature once in the [module manifest](../src/modules.json). [CMake](../src/CMakeLists.txt) uses the option value. [Native qmake](../src/core/core.pro) inverts the default if the corresponding `qmakeToggle` is present in `CONFIG`. Test the generated switches through `QWINDOWKIT_CONFIG` from `qwkglobal.h`. Both enabled and disabled switches are defined, so `#ifdef` cannot distinguish them.

### Static Analysis

Assess each diagnostic against its ownership, language and ABI constraints. A local exception applies only to the checked construct.

- Check QObject parent ownership and deferred deletion before classifying a leak. Check the destruction connection before accepting a non-owning item pointer in a registry.
- Preserve meta-object enum values, explicit underlying types and exported layouts. Changes for padding or enum size require an ABI review.
- `Q_DISABLE_COPY_MOVE` declares deleted special members. An explicit constructor can require direct initialization. Inspect the expanded declaration before changing either form.
- Keep resize constraint reads inside the input path because an application can change them between events. In QML, check visual clipping, pointer handlers and accessible actions before simplifying a control.

## Naming

| Item | Rule | Example |
|---|---|---|
| Build function | `qwk_` prefix, including utility functions used only by other files in `cmake/` | `qwk_add_win_rc` |
| File-internal build function | `_qwk_` prefix, called only within the defining file | `_qwk_configure_build_flags_collect` in `cmake/ConfigureBuildFlags.cmake` |
| Option and cache variable | `QWINDOWKIT_` prefix | `QWINDOWKIT_BUILD_QUICK` |
| Preprocessor macro | Prefix by module | `QWK_CORE`, `QWK_WIDGETS`, `QWK_QUICK` |
| Class | Upper camel case. Private implementations of public classes use the `Private` suffix. | `WidgetChromePrivate` |
| Member | Lower camel case | `effectCornerRadius` |
| Function that returns a value | Named after the value without the prefix `get`, as in Qt. Wrappers of the Windows API keep the names of the Windows API | `titleBarHeight()`, `isWindowsBuildOrGreater()` |
| Private header | `_p.h` suffix | `widgetchrome_p.h` |
| File in `cmake/` | Upper camel case, named after the feature | `AddWinRC.cmake` |
| Document | Upper camel case or a conventional repository name, with the language suffix defined in [AGENTS.md](../AGENTS.md#documentation-ownership) | `UserManual.zh-CN.md`, `CHANGELOG.md` |

## Comments

- Every declaration of the public interface carries a documentation comment in its public header, directly above the declaration, so that the comment is visible in the installed headers and in the tooltips of an IDE. The public interface consists of the installed headers. Doxygen parses the comments and publishes the reference documentation.
- A class, a structure, a function, a constant and a variable that a private header or a source file defines carries a documentation comment as well, unless its name and its signature state its purpose completely. Such a comment is placed above the definition in the source file if no header declares the entity. Doxygen does not publish these comments.
- A documentation comment is a `/** ... */` block with the Doxygen commands `@brief`, `@param`, `@return`, `@sa`, `@note`, `@warning`, and `@code` with `@endcode`. A class, an enumeration, every enumerator, every function including signals, every macro, and every property are documented. The `@brief` line of a function begins with a verb, and `@return` states the value for every case. A boolean query states "Returns whether ...". The `.cpp` files contain no documentation comments of the public interface.
- A comment of more than one line is a `/* ... */` block. Every line inside the block begins with ` *`, and the asterisk of each line, including the closing `*/`, is in the column of the asterisk of the opening `/*`. Consecutive `//` lines are not used. A single-line comment uses either `//` or `/* ... */`.
- Explain non-obvious constraints at the declaration or implementation that depends on them. Preserve the failure mechanism of a rejected implementation if it constrains future changes. Keep extended architectural rationale in this guide.
- Use the repository copyright and SPDX header for text formats that support comments. Preserve third-party notices. Follow the [writing rules](../AGENTS.md#writing-style).

## Tests

The [test guide](../tests/README.md) defines execution and result interpretation. [Repository rules](../AGENTS.md#judgment-and-communication) govern reuse of evidence.

- Register each test under its actual module, platform and tool requirements. State whether it checks a public contract, an implementation invariant or a regression.
- Use isolated build directories for independent consumers. Keep shared state only within a fixture with explicit dependencies and resource locks. Pass paths and configuration through the test registration.
- Bound waits, subprocesses and cleanup. Select assertions that distinguish the intended path from an early exit, a stale executable or an empty selection.
- For a new regression assertion, use a failing fixture or an isolated copy with the defect restored. Limit the negative check to the affected behavior.

## Known Issues

### CMake

- `cmake_parse_arguments` can absorb a misspelled keyword as a value of a preceding multi-value keyword. For example, `QT_LINK` after `SOURCES` was interpreted as a file name. Validate constrained values in addition to rejecting `UNPARSED_ARGUMENTS`.
- Quote scalar expansions. Unquoted lists and reparsed command lines can split values. A truncated Windows resource description is a reason to verify the generated resource as well as the input string.
- `qwk_sync_headers` tracks only its own forwarding headers. Clearing the entire directory also deleted `qwkconfig.h` and triggered unnecessary recompilation.
- Resolve paths used at configure time before writing files. Generator expressions such as `$<CONFIG>` belong in generation-time output.
- Find Qt in the directory that owns the targets or a common parent. A function-scoped `find_package` loses its variables on return. Targets imported in `src/` are invisible to sibling directories. Keep dependency lookup out of `qwk_link_qt_private`.
- **A static QWKQuick places the initializers of its QML resources in object libraries.** `qt6_add_qml_module()` returns them in `OUTPUT_TARGETS`, and consumers link their objects directly. A build of the target `QWKQuick` alone did not build them, and the installation, which installs their objects, failed in the qmake reconfiguration chain of a static build. `QWKQuick` therefore depends on the output targets. The qmake and MSBuild integrations compile the initializer sources of these object targets. Without them a static consumer linked successfully but could not instantiate `TitleBar`.
- **Qt warns about every private Qt module that a project finds.** The package configuration of a static build finds the private modules for the link dependencies of the archives, although the consumer includes no private header. `_qwk_find_private()` in `src/QWindowKitConfig.cmake.in` sets `QT_NO_PRIVATE_MODULE_WARNING` in the variable scope of the function, as Qt does for the dependencies of its own modules. The value of the consumer therefore stays unchanged, and a consumer that finds a private module itself still receives the warning. The function keeps only the imported targets of the lookups, therefore the package configuration tests `TARGET Qt6::<module>Private` instead of the `_FOUND` variables. Setting and restoring the variable around `find_dependency()` was rejected, because the `return()` of `find_dependency()` on a missing package skips the restoration.
- **CMake repeats static libraries on link lines with the OLD behavior of CMP0156**, which a minimum version below 3.29 selects. A target that links `QWKCore` directly and through `QWKWidgets` of a static build receives `libQWKCore.a` twice, and the Apple linker warns "ignoring duplicate libraries". The root `CMakeLists.txt` sets CMP0156 to NEW if the policy exists, which removes the repetition for the Apple and Windows linkers. The consumer projects of `tests/buildsystems/` set the policy as well, because the policy of a consumer determines its own link line, and the user manual describes the same setting for consumers. A minimum version range up to 3.29 was rejected, because it would also enable the scanning for C++20 modules of CMP0155. Qt 6.9 target creation functions previously reset this policy to OLD, which caused deprecation diagnostics with CMake 4.5. The same directory scope sets `QT_FORCE_CMP0156_TO_NEW`.
- **`check_ipo_supported` rejects OBJCXX, and `INTERPROCEDURAL_OPTIMIZATION` does not reach OBJCXX sources.** With OBJCXX in `LANGUAGES`, the check reports `language(s) 'OBJCXX' not supported` and therefore no support for any language. A version of `cmake/ConfigureBuildFlags.cmake` that passed every enabled language disabled link-time optimization in the whole Release build, and all tests still passed. With the property alone, the `.mm` sources were compiled without `-flto`. The function therefore checks C++ alone and adds `CMAKE_OBJCXX_COMPILE_OPTIONS_IPO` to OBJCXX sources explicitly. A change to the function must be checked by counting the `-flto` flags in `compile_commands.json`, because the tests do not detect missing link-time optimization.
- **On Windows, CMake `file(WRITE)` writes CRLF in text mode, and `file(READ)` converts the line endings back to LF.** The read-and-compare of generated files therefore still holds on Windows, and the generated headers are CRLF as well. A comparison of two generated files must apply the same line-ending handling to both sides.

### Qt

- A local `processEvents()` loop can leave `DeferredDelete` events pending. Flush them with `QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete)` before checking removal of a `Loader` item.
- Qt Designer role keys are identifiers. Follow the [dynamic property rules](./UserManual.md#dynamic-property-in-qt-designer) to avoid translation by `uic`.
- **Cocoa opacity.** `QNSWindow` derives `isOpaque` from the surface format, opacity and mask. Assigning `NSWindow.opaque` had no lasting effect. Use `backgroundColor` and a translucent surface for native effects.
- **`QMainWindow::setMenuWidget()` deletes the menu bar that it replaces.** A `TitleBar` that receives `QMainWindow::menuBar()` must receive it before `setMenuWidget()` installs the title bar, otherwise the menu bar is deleted. `tst_titlebar` checks the documented order.
- **`QWindow::flagsChanged` exists only since Qt 6.10.** The window chrome converges the window flags at the show event of the host, and at every `flagsChanged` of a `QWindow` host since Qt 6.10. The QML `TitleBar` reads the flags of its window when the window changes or is shown and at every `flagsChanged` since Qt 6.10, because a binding to `flags` is not updated before Qt 6.10 and Qt Quick reports it with the warning "depends on non-NOTIFYable properties".
- **`qobject_cast()` compares meta-objects by address.** In a static build, the Qt Designer plugin and `tst_designerplugin` each contain a copy of `QWKWidgets`, and the widget that the plugin creates is not a `QWK::TitleBar` of the copy in the test. The test therefore checks the class name with `QObject::inherits()`. The two copies of `QWKCore` also define the Objective-C classes of the Cocoa backend twice, and the Objective-C runtime reports the duplicates and uses one of the definitions.

### C++ Standard Library

A moved-from `std::function` can retain a callable. Moving a small functor under libc++ previously allowed a reentrant callback to delete a window twice. Take a single-use callback with `std::exchange(callback, nullptr)` before invoking it.

### Windows Toolchain

- Run batch setup and dependent commands within the same command interpreter. Quoting across shell boundaries can change argument parsing. Keep batch file text compatible with the target code page.
- For MSVC consumers, check `/Zc:__cplusplus` and `/permissive-` in the effective options. A project default can override an imported property.

### CI

The [workflow](../.github/workflows/ci.yml) pins the Qt installer because aqtinstall 3.3.0 could not resolve the per-toolchain repository layout for Qt 6.12.0 on Windows. Pair each Apple toolchain with a Qt-supported SDK. Qt versions before 6.9.2 in the supported range link AGL, which Xcode 26 no longer provides.

### Text Processing

Follow the [file editing rules](../AGENTS.md#code-conventions). Restrict substitutions to the intended lines and inspect the diff. Count individual matches for repeated occurrences on a single line. A nonzero `git clang-format --diff` result can indicate formatting differences.
