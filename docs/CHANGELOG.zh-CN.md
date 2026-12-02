# 更新日志

**语言：** 简体中文 | [English](../CHANGELOG.md)

历史版本名称和日期以 Git 标签为准，保留 `1.1`、`1.2`、`1.3` 等原始名称。各版本记录上一个标签之后的提交，首个版本记录初始实现。没有对应标签的开发版本号变更（包括 `1.5.1`）归入下一个版本的更新。每个版本的内部改动合并为一句。

## 1.6.0 — 未发布

提交范围：[`1.5.0..18aa5cc`](https://github.com/stdware/qwindowkit/compare/1.5.0...18aa5cc)。

### 新功能与行为变化

- 新增 macOS Liquid Glass 效果，支持 regular 和 clear 样式、着色和圆角。(#233)
- 新增窗口属性 `dwm-border-color`，用于设置 Windows 11 边框颜色。(#226)
- 新增窗口属性 `no-system-menu`，用于禁用 Windows 原生系统菜单。
- AppKit 在关闭面板后会重新显示 macOS 系统按钮，现在系统按钮保持隐藏。(#228)
- 可以通过 `QWK_DISABLE_FLICKER_WORKAROUND` 关闭 Windows 缩放闪烁的规避措施。
- 可以通过 `QWK_DISABLE_SAFE_AREA_WORKAROUND` 关闭 macOS Widgets 安全区的规避措施。(#255)
- 在不受支持的 `QDockWidget` 上设置窗口代理时输出警告。
- `windowAttribute()` 可以从 QML 调用，QML 可以读回自己设置的窗口属性。
- 命中测试改按 Qt 实际投递鼠标输入的区域判断：Qt Quick 元素按包含祖先在内的完整变换以及 containment mask 判断；控件按自身及所有祖先的矩形与遮罩判断。
- 命中测试忽略禁用的 hit-test visible 控件、设置了 `Qt::WA_TransparentForMouseEvents` 的控件，以及系统按钮位于标题栏之外的部分。没有标题栏的窗口没有系统按钮，全透明的控件仍然参与命中测试。完整规则见教程。
- 构建不再依赖 qmsetup 子模块。输出目录通过 `QWINDOWKIT_BUILD_DIR` 或各个 `QWINDOWKIT_BUILD_*_DIR` 变量设置，测试通过 `QWINDOWKIT_BUILD_TESTS` 启用。(#257)
- Qt Quick 示例新增 FPS 显示。
- Qt 6.3 及更高版本：生成并安装供 Qt Creator 和 `qmllint` 使用的 QML 模块元数据 `qmldir` 与 `QWKQuick.qmltypes`。CMake 包设置 `QWindowKit_QML_IMPORT_PATH`，qmake 的 `.pri` 将安装目录加入 `QML_IMPORT_PATH`。
- CMake 包在查找 Qt 之前报告请求了但未构建的组件，将缺失的可选组件视为未找到，并使用构建时的 Qt 主版本，该版本记录在 `QWindowKit_QT_VERSION_MAJOR` 中。
- macOS：与 Qt 兜底上下文一致，只有设置了 `Qt::WindowMaximizeButtonHint` 时，双击自定义标题栏才会最大化或还原窗口。
- 设置未知或越界的系统按钮角色时忽略该调用。`setTitleBar(nullptr)` 移除标题栏。标题栏的每次变化（包括首次设置）都会清除系统按钮和 hit-test visible 控件的注册，并为每个被清除的系统按钮发出 `systemButtonChanged(role, nullptr)`。销毁当前标题栏与移除标题栏效果相同，并以 `nullptr` 发出标题栏变化信号。(#270)
- 嵌套调用中对同一窗口属性的成功写入优先于外层调用，外层调用返回 false；重建窗口时每个缓存的属性最多回放一次。Windows 特效属性在必需的平台调用失败时返回 false。

### 兼容性

- Linux：已安装的头文件 `qwindowkit_linux.h` 由 `qwindowkit_x11.h` 和 `qwindowkit_wayland.h` 取代。Wayland 上下文要求 Qt 6.5 或更高版本，X11 上下文要求 Qt 启用 `xcb` 特性；其他配置使用 Qt 兜底上下文。
- Windows：`qwindowkit_windows.h` 不再包含 Qt 私有头文件 `qwinregistry_p.h`，也不再提供 `WindowsRegistryKey`。`QWK::Private::readRegistryDword()` 读取 `REG_DWORD` 值，以及不超出 DWORD 范围的 `REG_QWORD` 值。
- 私有头文件：窗口上下文的钩子 `virtual_hook()` 改为有类型的虚函数，删除 `WindowItemDelegate::window()`，新增 `WindowItemDelegate::containsScenePoint()`，分发器状态移到新安装的私有头文件 `eventdispatch_p.h`。`AbstractWindowContext::windowAttributeChanged()` 不再接收旧值，删除 Windows 10 边框的模拟绘制，`WidgetItemDelegate` 和 `QuickItemDelegate` 会保存被替换的光标。新增私有头文件 `screenrectcallback_p.h`、`styleagentregistry_p.h`、`quicksystembuttonarea_p.h` 和 `qmltypes_p.h`。继承私有类的代码需要相应调整。
- 首次调用 `setTitleBar()` 会清除在此之前的注册，而 1.5.0 会保留这些注册。应用需在设置标题栏之后注册系统按钮和 hit-test visible 控件。(#270)
- 私有头文件：`WindowAgentBasePrivate` 声明了纯虚函数 `notifyTitleBarReplaced()` 和 `notifyTitleBarDestroyed()`，因此成为抽象类；新增 `AbstractWindowContext::removeTitleBar()`。(#270)
- CMake：`find_package(QWindowKit)` 不再在使用方的作用域中设置 `QT_VERSION_MAJOR`，使用方改为读取 `QWindowKit_QT_VERSION_MAJOR`。
- Qt Quick：在 Qt 6.3 及更高版本中，生成的注册代码在加载库时注册 `QWindowKit` QML 模块。静态构建仍需调用 `QWK::registerTypes()`，该函数引用生成的注册代码。
- `WindowAgentBase::SystemButton` 的底层类型固定为 `int`，源码兼容。

### 问题修复

- Windows：安装自定义边框时保留客户区几何尺寸，防止窗口漂移，更新标题或图标时保持窗口可见。(#243)
- Windows：自定义边框只应用于受管理窗口的 `WM_NCCALCSIZE`，并在嵌套消息中保留窗口上下文。(#258, #265)
- Windows：转发标题栏点击时保留鼠标左键状态，并保留排队的标题栏按钮状态切换。(#259, #267)
- Windows：修复顶部边框重叠，Qt Quick 的 Windows 10 边框元素随窗口代理一起销毁。Qt Quick 边框由场景图节点绘制，原生边框在渲染线程上绘制，不访问窗口上下文。(#229, #252)
- Windows：重建原生窗口时保留显式设置的 `extra-margins` 和 `dark-mode` 属性，Windows 10 边框随激活状态调整的边距不再改写缓存的属性。
- Windows：报告特效属性的失败，特效无法应用时恢复之前的边框边距，并保留嵌套更新设置的较新材质。
- Windows：宽度或高度固定的窗口，其标题栏仍可拖动。
- Windows：为每个窗口保留其前一个窗口过程，将 `WM_NCDESTROY` 交给原窗口过程链，并在窗口或上下文销毁后停止系统菜单和原生句柄的回调。
- Windows：修正强调色。
- 生命周期：回调在事件分发过程中或窗口过程中销毁窗口、窗口代理或事件分发器时不再崩溃；事件过滤器在分发过程中重新注册自身时，不再被反复调用。
- macOS：修复无效的窗口代理访问，处理不可用的系统按钮，在代理清理前保留原生视图，并防止系统按钮区域销毁后崩溃。(#234, #242, #255)
- macOS：原生布局后保留自定义的系统按钮位置，并防止安全区边距使控件内容偏移。(#131, #166, #255)
- macOS：恢复窗口菜单中的“填充”和“居中”操作。(#235)
- macOS：Qt Quick 系统按钮区域跟随所有祖先元素的变换以及窗口的变化，原生按钮按变换后的区域放置，并停止使用已被替换或其窗口已销毁的区域回调。
- macOS：删除只做转发的 Cocoa 方法替换。
- macOS 与 Windows：接收者创建或销毁 StyleAgent 时，StyleAgent 通知保持安全；接收者触发嵌套通知时，传递最新的主题和强调色。
- Linux：修复 X11 系统菜单抓取指针导致界面卡死的问题，检查缺失的原生资源，并修正 Wayland 菜单坐标、API 可用性检查和原生调用签名。(#213)
- Qt 兜底上下文：宽度或高度固定的窗口按轴分别计算缩放边缘；不再显示缩放光标时，完整恢复应用设置的光标。
- 手动移动窗口时，标题栏上被抓住的点保持在可用的屏幕区域内，多显示器配置下的负坐标同样保留。
- 构建与安装：修复 Windows 7 构建和使用新版 Apple Clang 的 macOS ARM64 下游构建，保留父项目设置的输出目录，并在禁用 StyleAgent 时不安装其头文件。(#250)
- 构建与安装：MSBuild 属性表中的静态导入宏传给编译器，静态构建的 qmake 文件加入 Windows 系统库，并且只安装当前配置中各模块的 qmake 文件。
- Qt Quick：修复 FPS 采样，以及禁用 StyleAgent 时的构建。
- 示例：保留 Linux 上的自定义标题栏，修正 QML 窗口和效果配置，并在注册标题栏和系统按钮之前设置 QML 窗口代理。(#239)

其他重构和优化，包括依赖、文档、测试和 CI 更新。

## 1.5.0 — 2026-01-18

提交范围：[`1.4.0..1.5.0`](https://github.com/stdware/qwindowkit/compare/1.4.0...1.5.0)。

### 新功能与行为变化

- 新增 Linux 原生系统菜单支持，适用于 Qt 6 X11 和 Wayland。 (#203)
- 为 StyleAgent 新增强调色读取和变更通知。 (#205)
- 支持处理 Windows 非客户区触摸事件。 (#211)
- 在 macOS 全屏模式下显示窗口标题。 (#197)
- 始终构建 Qt 回退窗口上下文。
- Windows 标题栏最大化操作不再要求设置 `Qt::WindowMaximizeButtonHint`。 (#198)

### Bug 修复

- 修复手动移动或缩放窗口在鼠标释放后仍继续响应的问题。
- 改进 Windows 10 顶部边框处理，移除导致几何异常的自定义边距逻辑。 (#48)
- 防止隐藏或禁用的系统按钮拦截标题栏输入。 (#199)
- 修复 Qt 6.10.1 及更高版本、Qt 6.11、Linux Qt 5，以及 Windows 下定义 `WIN32_LEAN_AND_MEAN` 时的构建问题。
- 修复 CMake 变量处理，并避免作为子项目构建时覆盖父项目设置。

其他重构和优化，包括依赖和文档更新。

## 1.4.0 — 2025-05-23

提交范围：[`1.3.2..1.4.0`](https://github.com/stdware/qwindowkit/compare/1.3.2...1.4.0)。

### 新功能

- 为 Widgets 示例标题栏新增窗口置顶按钮。 (#162)

### Bug 修复

- 原生句柄重建时保留窗口属性及其应用顺序，并修复属性更新逻辑。
- Windows：修复修改窗口标志后原生标题栏重新出现、系统菜单操作可用状态错误，以及视觉效果背景异常。 (#162)
- Windows：修复顶部边框绘制和高 DPI 下 Qt Quick 边框厚度错误。 (#167)
- 修正标题栏可拖动区域判断，避免点击系统按钮时开始拖动窗口。
- macOS：修复 `setSystemButtonVisible` 不生效，并在 Qt 6 下使用正确的 QVariant 类型 API。 (#175, #181)
- 修复 Qt Quick 潜在崩溃和窗口重新打开异常。 (#179)
- 修复旧 Windows SDK 兼容性和缺失的 Windows API 声明。
- 将 Windows 示例构建为 GUI 应用程序。

其他重构和优化，包括依赖和文档更新。

## 1.3.2 — 2025-02-09

提交范围：[`1.3.1..1.3.2`](https://github.com/stdware/qwindowkit/compare/1.3.1...1.3.2)。

### Bug 修复

- 避免使用旧 Qt 不支持的表面类型枚举值，修复旧版本 Qt 的编译错误。 (#161)

## 1.3.1 — 2025-02-09

提交范围：[`1.3..1.3.1`](https://github.com/stdware/qwindowkit/compare/1.3...1.3.1)。

没有功能变化或 Bug 修复；此标签仅修正项目版本元数据。

## 1.3 — 2025-02-09

提交范围：[`1.2..1.3`](https://github.com/stdware/qwindowkit/compare/1.2...1.3)。

### Bug 修复

- 修复子无边框窗口及 Windows 原生事件处理相关的崩溃。 (#151)
- 修复 Qt 6.8.1 下的 Windows 注册表访问。 (#154)
- 修正计算 Windows 系统尺寸时的 DPI 换算。
- 修复启用 Windows 视觉效果后出现原生标题栏的问题，并缓解 Direct3D 窗口缩放闪烁。
- 修复非整数显示缩放比例下 Windows 10 边框布局异常。
- 阻止使用存在严重上游 Windows 窗口问题的 Qt 6.6.0 和 6.6.1 构建。
- 修复编译和 qmake 集成问题、QML 示例行为，以及 Widgets 示例中视觉效果选择不互斥的问题。 (#137)

其他重构和优化，包括依赖和文档更新。

## 1.2 — 2024-09-10

提交范围：[`1.1..1.2`](https://github.com/stdware/qwindowkit/compare/1.1...1.2)。

### 新功能与行为变化

- 新增 Windows 原生系统菜单处理，支持窗口图标点击行为和鼠标交互。
- 改进固定宽度、固定高度和固定尺寸窗口的命中测试，并遵守最大化按钮标志。
- 调整 Qt 5 Quick 命中测试 API 的签名，接受可修改的项目指针以兼容 QML。 (#94)

### Bug 修复

- 修复 macOS 标题栏按钮显示异常。 (#75)
- 修复原生子控件处理，并避免 Windows 命中测试返回未知结果时异常终止。 (#125, #133)
- 自动移除已销毁的命中测试项目注册。
- 兼容 Qt 5.15 及更高版本的 `QObjectPrivate::threadData` 类型变化。 (#98)
- 修复已安装 CMake 包的依赖查找、qmake 静态导入宏和 MSBuild 集成。 (#81)
- 修复示例窗口行为及系统菜单事件处理。

其他重构和优化，包括依赖和文档更新。

## 1.1 — 2024-04-30

提交范围：[`1.0.1..1.1`](https://github.com/stdware/qwindowkit/compare/1.0.1...1.1)。

### 新功能与行为变化

- CMake 默认关闭 Qt Quick 模块，需要通过 `QWINDOWKIT_BUILD_QUICK` 显式启用。
- 代理变更信号允许传递可修改的标题栏和系统按钮对象。

### Bug 修复

- 修复同时使用多个 macOS 窗口时的崩溃。
- 修复窗口居中，以及关闭后重新显示时的原生句柄跟踪问题。 (#34)
- 修复 Qt Quick 初始化、QML 导入，以及其他渲染后端下的边框绘制问题。
- 改进 Windows 10 顶部边框处理，并兼容 Qt 6.6.1 的无边框窗口行为。 (#23)
- 正确调用动态解析的 Windows API，修复旧系统兼容性问题。
- 修复 CMake 包配置、MSBuild 集成，以及禁用 StyleAgent 时的构建问题。

其他重构和优化，包括依赖和文档更新。

## 1.0.1 — 2024-01-01

首个带标签的版本：[`c2e349f`](https://github.com/stdware/qwindowkit/tree/1.0.1)。

### 新功能

- 提供 Qt Widgets 和 Qt Quick 窗口代理，支持自定义标题栏、系统按钮、可拖动区域，以及窗口移动和缩放。
- 提供 Windows 和 macOS 原生窗口上下文，以及其他平台使用的 Qt 回退窗口上下文。
- 支持 Windows 系统菜单、Windows 11 Snap Layout，以及可选的 Windows 系统边框和 Windows 10 顶部边框修正。
- 新增 Windows 深色模式、Mica、Mica Alt 和 Acrylic 窗口属性。
- 支持 macOS 系统按钮自定义位置、模糊效果和系统外观变更通知。
- 提供 StyleAgent 主题通知、窗口居中和置前 API，以及 CMake、qmake 和 MSBuild 集成。

### Bug 修复

- 修复初始实现中的 Windows 标题栏拖动、悬停、命中测试、最大化、可见性、阴影和顶部边框问题，包括 Windows 7 窗口异常。 (#9)
- 修复 macOS 窗口和模糊视图行为，以及 Qt Quick 集成问题。
- 修复 Qt 5 编译问题，并确认 Qt 5.12.8 兼容性。

其他重构和优化。
