<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# 开发指南

**语言：** 简体中文 | [English](./Development.md)

本指南规定实现规范，说明架构约束。协作、审查与文档管理见[仓库约定](./AGENTS.zh-CN.md)。应用配置与集成见[用户手册](./UserManual.zh-CN.md)。

## 项目结构

| 目录 | 内容 |
|---|---|
| `src/core` | QWKCore：`WindowChrome`、其私有实现与设置快照 |
| `src/core/backends` | 每个平台各一份的平台后端、后端注册表，以及基于 Qt 的后端共用的标题区域输入处理 |
| `src/core/kernel` | 后端所继承的原生事件分发器与共享事件分发器 |
| `src/core/shared` | 窗口移动、边框绘制支持及平台工具 |
| `src/widgets` | QWKWidgets：`WidgetChrome` 与 `TitleBar` |
| `src/quick` | QWKQuick：`QuickChrome`、附加类型 `WindowChrome`，以及 QML 类型 `TitleBar` 与 `WindowButton`，与 `src/widgets` 互不依赖 |
| `src/designer` | `TitleBar` 的 Qt Designer 插件 |
| `cmake` | 构建函数，一个文件提供一项功能 |
| `share` | 供使用方编译的初始化源码、qmake 模块模板和特性文件、MSBuild 模板、xmake 规则及 Meson 子项目 |
| `examples` | 可运行的示例，使用其自身的 `qwk_add_example`，不经过 `src/` 的构建函数 |
| `tests` | 测试，见「测试」 |
| `LICENSES` | QWindowKit 部分代码所源自的项目的许可证文本 |
| `docs` | 用户手册、迁移指南、开发指南、待验证事项和译文 |

[模块清单](../src/modules.json)定义库文件列表、平台分组、基础模块、直接 Qt 依赖、功能开关、版本、界面模块选择、示例目录和初始化源文件。CMake 与原生 qmake 读取同一份数据。`qmake/` 包含原生 qmake 构建的公共规则，`vcpkg-overlay/` 包含本地端口。

## 架构

### 组件

| 组件 | 位置 | 职责 |
|---|---|---|
| `WindowChrome` | `src/core/windowchrome.h` | 一个窗口的公开对象：设置、命中测试函数与平台能力查询 |
| `WindowChromePrivate` | `src/core/windowchrome_p.h` | 宿主接口和组件协调 |
| `ChromeAttachment` | `src/core/chromeattachment_p.h` | 宿主窗口、原生句柄、必要标志以及后端和自绘边框的生命周期 |
| `WindowChromeWatcher` | `src/core/windowchromewatcher_p.h` | 宿主和窗口事件的分发、单次事件的命中测试以及当前附着期间的 `ButtonInput` |
| `TitleBarButton` | `src/core/titlebarbutton_p.h` | 按钮标识、顺序、标签、默认尺寸、原生按钮替换条件、装饰提示、可见性、可用性和选中状态 |
| `DrawnBorder` | `src/core/shared/drawnborder_p.h` | Widgets 和 Quick 自绘边框的颜色选择和更新顺序 |
| `ChromeButtonActions` | `src/core/chromebuttonactions_p.h` | 按钮处理器、默认动作和最大化条件 |
| `QuickRoleRegistry` | `src/quick/quickchrome_p.h` | 角色注册顺序和原生按钮区域观察器 |
| `QuickChromeBinding` | `src/quick/quickchromeattached_p_p.h` | 附加对象与窗口的关联和信号连接 |
| `Win32CaptionInput` | `src/core/backends/win32frame_p.h` | 非客户区鼠标输入、命中状态和贴靠布局 |
| `Win32NonClientFrame` | `src/core/backends/win32frame_p.h` | 原生客户区几何计算与窗口样式消息 |
| `Win32SystemMenu` | `src/core/backends/win32frame_p.h` | 窗口图标交互、系统菜单和菜单期间的鼠标钩子 |
| `Win32FrameAppearance` | `src/core/backends/win32frame_p.h` | 边框颜色、圆角和深色边框 |
| `Win32DwmApi` | `src/core/backends/win32dwmapi_p.h` | 可替换的 DWM 原生调用 |
| `ChromeSettings` | `src/core/chromesettings_p.h` | 隐式共享的设置快照。`differences()` 向后端报告变化的字段 |
| `PlatformBackend` | `src/core/backends/platformbackend_p.h` | 一个窗口外框的原生侧。`attach()` 把全部设置应用到新的原生窗口，`detach()` 恢复原生状态 |
| `BackendRegistry` | `src/core/backends/backendregistry_p.h` | 按平台插件选择后端描述符。测试通过 `BackendOverride` 在指定作用域内替换选择结果。后端实例保存名称和能力查询函数，其有效期不依赖于描述符的生命周期。 |
| `CaptionInputFilter` | `src/core/backends/captioninputfilter_p.h` | 以 Qt 事件实现移动、双击最大化、系统菜单与模拟的缩放边框，由 Qt、X11、Wayland 与 Cocoa 后端共用 |
| `WidgetChromePrivate` | `src/widgets/widgetchrome_p.h` | 顶层 `QWidget` 的宿主：经 `childAt()` 的命中测试、光标、窗口标志与 Widgets 的平台组件 |
| `QuickChromePrivate` | `src/quick/quickchrome_p.h` | `QQuickWindow` 的宿主：在可视树上进行命中测试，以及 Qt Quick 的平台组件 |
| `QuickChromeAttached` | `src/quick/quickchromeattached_p.h` | QML 类型 `WindowChrome` 的附加属性和可调用方法 |
| `QuickChromeAttachedPrivate` | `src/quick/quickchromeattached_p_p.h` | 附加对象的目标、元素角色、待应用的赋值和窗口绑定 |
| `QuickAreaTracker` | `src/quick/quickareatracker_p.h` | 观察角色为 `NativeButtonArea` 的元素的场景几何 |

| 平台 | 后端 |
|---|---|
| Windows | `win32backend.cpp` 中的 `Win32Backend`，以及 `Win32WindowProcHook`、`Win32FrameMargins`、`Win32WindowEffects` 与 `Win32FrameRestoration` |
| macOS | `cocoabackend.mm` 中的 `CocoaBackend`，以及 `NSWindowProxy`、`CocoaSystemButtons`、`CocoaWindowEffects`、`CocoaGlassEffect` 与 `CocoaProcessHooks` |
| Linux X11 | `x11backend.cpp` 中的 `X11Backend`，派生自 `QtBackend` |
| Linux Wayland | `waylandbackend.cpp` 中的 `WaylandBackend`，派生自 `QtBackend` |
| 其他平台插件 | `qtbackend.cpp` 中只使用 Qt 的 `QtBackend` |

### 所有权与生命周期

宿主以直接子对象的形式持有窗口外框。`WindowChrome::find()` 在这些子对象中查找。两个界面模块在库初始化时通过 `WindowChromePrivate::registerHostResolver()` 注册宿主解析函数。`QQuickWindow` 对应 `QuickChrome`。Qt 未导出 `QWidgetWindow` 的元对象，因此 Widgets 解析函数通过 `QApplication::topLevelWidgets()` 匹配窗口句柄。

工厂函数在初始化之前开始监视公开对象的生存期。如果回调销毁了对象，工厂函数返回空指针。宿主解析结果为空时继续调用下一个解析器。已识别宿主的解析结果即使包含空指针，也必须终止查找。先前的查找流程在附着期间删除对象后可能返回悬空指针或再次创建窗口外框。

CMake、qmake、MSBuild、xmake 和 Meson 集成均将相同的模块引用编入使用方。此前仅链接共享库不能保证加载模块，静态链接还可能丢弃宿主解析器或 QML 注册代码。两类回归测试均不在 C++ 中引用相应模块。Core 不依赖任一界面模块。

启用的窗口外框持有后端。原生附着还要求存在有效的原生表面。每次解除附着均通过 `detached()` 释放原生钩子。仅在 `shouldRestoreNativeState()` 允许时恢复窗口边框。在表面或宿主销毁期间恢复边框会导致闪烁。QObject 的销毁通知晚于派生类析构，因此 Widgets 检查 `QWidgetData::in_destructor`。

每次附着和脱离都会增加 `PlatformBackend::generation()` 的值。`attachmentGuard()` 返回的谓词检查生存期、代次和原生句柄。执行可能重入窗口外框的原生调用时，调用方在调用前后比较该计数，因为原生回调可能让后端脱离并附着到新的原生窗口。`destroyBackend()` 在脱离之前把后端移出成员，使脱离期间重入的 `sync()` 不会使用它。

### 窗口标志

后端通过 `requiredFlags()` 声明其窗口所需的窗口标志：基于 Qt 的后端为 `Qt::FramelessWindowHint`，Cocoa 后端为 `Qt::ExpandedClientAreaHint` 与 `Qt::NoTitleBarBackgroundHint`，Windows 后端没有。宿主在创建后端时补上缺少的标志，在宿主每次收到 `QEvent::Show` 时再次补上，并在销毁后端时只移除自己添加的标志。显示事件是收敛点，因为应用程序可能在窗口外框之后才设置标志（例如 QML 中的 `flags` 属性），而 `QWindow::flagsChanged` 自 Qt 6.10 起才存在。控件在其 `QWindow` 显示之前收到显示事件，因此对每种宿主而言，宿主的显示事件都先于原生显示。自 Qt 6.10 起，`QWindow` 宿主与 Qt Quick 宿主还在每次 `QWindow::flagsChanged` 时收敛，使应用程序修改可见窗口的标志后，窗口立即重新获得所需的标志。控件宿主不使用该信号，因为 `QWidget::setWindowFlags()` 在重设父对象的过程中写入 `QWindow` 的标志，之后才保存控件自身的标志，会覆盖期间写入的标志。Qt 6.10 之前，`QWindow::setFlags()` 既不发出信号也不发送事件，因此可见的 `QWindow` 宿主在下次显示时重新获得这些标志。对已有原生窗口的控件，`WidgetChromePrivate::setHostFlags()` 使用 `QWidget::overrideWindowFlags()` 与 `QWindow::setFlags()`，因为 `QWidget::setWindowFlags()` 会隐藏可见的窗口。

### 设置与重放

私有清单 `QWK_CHROME_PROPERTIES` 规定属性类型、访问函数和通知顺序。每个可写属性还规定默认值和唯一的字段掩码。快照存储、差异比较、待应用值的写入和 QML 转发共用此清单。公开声明保留显式形式以生成接口文档。Quick 测试比较两个元对象，并用独立的测试值验证每个可写属性。

`updateSettings()` 将新快照与已存储的 `ChromeSettings` 比较。没有差异时不发送通知。`enabled` 变化时调用 `sync()`。其他情况下，已附着的后端接收设置快照与变更字段掩码。处理完成后，仍存在的窗口外框按当前值发出通知，其中包括重入期间的修改。每次新附着均应用完整快照。因此实际特效可能先于请求特效的通知发生变化。

强类型属性支持 QML 访问和 C++ 编译期检查。平台自由函数无法直接从 QML 调用。1.x 的字符串键与 `QVariant` 值使类型错误延迟到运行时才暴露，并且重放互斥特效时还需显式管理顺序。

### 命中测试

`WindowChromePrivate::roleAt()` 先应用命中测试函数，再通过虚函数 `itemRoleAt()` 应用元素的角色，二者都不提供角色时返回 `Interactive`。`NativeButtonArea` 从不参与，因此其祖先的角色生效。

Widgets 把角色保存在动态属性 `qwkChromeRole` 中，Qt Designer 也可以设置该属性。命中测试调用 `QWidget::childAt()`，它返回该点上最深的可见子控件，并与 Qt 的鼠标输入一样应用几何、遮罩与 `Qt::WA_TransparentForMouseEvents`，然后沿父链找到第一个已启用的带角色控件。因此角色不需要注册，控件也可以在加入窗口之前获得角色。

Qt Quick 的角色保存在附加对象上。命中测试先排除不在任何已注册角色范围内的点，再按绘制顺序从前向后遍历可视树。z 值为负的子元素排在父元素之后。此前仅查询带角色的元素，导致单击上层 `MouseArea` 时下层关闭按钮仍可关闭窗口。禁用指针处理器后，汇总的鼠标按钮标志可能保留，因此 `acceptsPress()` 分别检查元素本身和每个已启用的指针处理器。`MouseArea.enabled` 可以独立于 `QQuickItem::isEnabled()`。系统按钮内部的输入接收器默认沿用按钮角色。

包含判断通过 `itemTransform()` 的逆变换映射该点，并调用应用包含遮罩的 `contains()`。裁剪祖先按其边界而不是 `contains()` 限制其后代，与 Qt Quick 的输入投递一致：Qt 6.11 及之后的版本使用 `QQuickItemPrivate::eventHandlingBounds()`，即元素的矩形按其指针处理器的最大边距扩大，更早的版本使用 `QQuickItem::clipRect()`。早先的实现用 `contains()` 检查裁剪祖先，因此裁剪祖先的包含遮罩会排除其子元素中 Qt 仍会投递输入的部分。被剔除（culled）的元素及其后代不参与命中测试，因为输入投递会跳过它们。

关闭 `Drawer` 后，Qt Quick Controls 的覆盖层仍可能保持可见，以接收边缘手势。覆盖层可能将按下事件直接分发到场景并消耗该事件，导致先安装的窗口事件过滤器收不到该事件。由于覆盖层接受所有鼠标按键，原有命中测试还会将空覆盖层识别为交互元素。当前命中测试仅忽略没有可视子项的 `QQuickOverlay` 的鼠标按键掩码。指针处理器和弹出窗口仍参与命中测试。

存在具有窗口外框的 Quick 窗口时，所有此类窗口共用一个应用级事件过滤器。该过滤器先于窗口事件过滤器将鼠标按下、释放、双击和移动事件分发给对应的 `WindowChromeWatcher`。窗口事件过滤器跳过已注册目标的这些事件，避免重复分发。Widgets 和普通窗口仍在窗口级接收事件。

### 系统按钮

`TitleBarButton` 表规定按钮角色、对象名称、装饰提示和可翻译的标签。两个前端均按表中顺序创建按钮。Quick 控件使用 `createObject()` 设置按钮的对象父级，因为先前使用的 `Repeater` 委托不在 `findChild()` 搜索的 QObject 子树中。两个模块共用翻译上下文 `QWK::TitleBar`。

`WindowChromeWatcher` 将未被消费的鼠标按键事件转交 `ButtonInput::handle()`。在同一系统按钮角色上按下并释放鼠标左键，将一次激活动作入队。由窗口移动或缩放消费的按下事件不能激活按钮。排队执行可避免动作在事件分发期间销毁接收对象。对于由窗口外框处理的 `WindowIcon` 事件，定时器区分单击和双击。

每次原生附着对应一个 `ButtonInput` 实例。销毁实例同时取消按下状态、计时器和排队中的激活。此前以外框为排队上下文，禁用后立刻重新启用仍会执行旧单击。即使窗口管理器消费了释放事件，不带左键的移动事件也会结束拖动。

动作识别在窗口层执行，因为角色可能来自命中测试函数或没有单击信号的元素。只在 `TitleBar` 中绑定动作会遗漏这两种情况。在 Windows 上，`WindowIcon` 默认映射到 `HTSYSMENU`，原生菜单在按下时打开。自定义图标处理函数使原生命中结果变为 `Interactive`，以便窗口外框接收按键事件。

Widgets 仅在 `QToolButton::mouseReleaseEvent()` 调用期间识别鼠标单击。此前延迟清除释放标记，若释放未产生单击，紧随其后的程序调用也会被忽略。Quick 在发出 `clicked()` 前将键盘和辅助功能激活排队，信号处理函数可以通过禁用外框取消动作。内置按钮的可见性采用统一的装饰规则。最大化按钮的可用性还取决于尺寸约束、全屏状态和自定义处理函数。

`Close` 和 `WindowIcon` 的双击动作使用 `QWindowSystemInterface::handleCloseEvent()`。调用 `QWindow::close()` 曾导致 `QWidgetWindow` 发送非自发关闭事件。Qt 支持帮助模式时，`Help` 使用 `QWindowSystemInterface::handleEnterWhatsThisEvent()`。`StayOnTop` 通过 `setHostFlags()` 修改标志，避免隐藏或重建窗口。

### 窗口边框

窗口外框在后端的生存期内持有 `DrawnBorder` 组件。Core 监听边框设置和原生窗口变化，Widgets 和 Quick 分别提供绘制表面。绘制期间的几何变化通知可能触发设置修改。先前的嵌套绘制结束后，外层绘制会重新写入旧颜色。组件在报告可见性之前根据最新设置再次更新。

在 Windows 11 上，Win32 后端通过 `DwmSetWindowAttribute(DWMWA_WINDOW_CORNER_PREFERENCE)` 应用 `windowCornerPreference`，不依赖系统边框。公开枚举值与 `DWM_WINDOW_CORNER_PREFERENCE` 一致。微软仅公开了该属性的写入接口，因此后端跳过初始默认值，按 HWND 记录成功的覆盖操作。仅在覆盖成功后，重置偏好或从仍然存在的窗口移除装饰时才会恢复 `DWMWCP_DEFAULT`。

`PlatformBackend::hasSystemBorder()` 报告后端的窗口是否保留系统边框：Cocoa 后端总是保留，Windows 后端在启用 `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS` 时保留，无边框的 Qt 后端从不保留。在保留系统边框的 Windows 上，`Win32Backend` 在 `applySettings()` 中写入 `DWMWA_BORDER_COLOR`，并在 `WM_ACTIVATE` 时再次写入，因为 DWM 只保存一种颜色，由激活状态选择。没有系统边框的窗口由其所在模块绘制边框。`DrawnBorder::colorFor()` 为两个模块统一给出规则：后端存在且没有系统边框、窗口既未最大化也未全屏、宽度大于 0 时，返回激活状态对应的颜色。

`WidgetDrawnBorder` 把一个子控件保持在其他子控件之上，这是顶层控件的必要做法，因为窗口自身在其子控件之下绘制。该子控件设置 `Qt::WA_TransparentForMouseEvents`，因此也被 `QWidget::childAt()` 跳过，不参与命中测试；每次 `ChildAdded` 与 `ChildPolished` 之后，它都由事件循环重新提升到最上层。`QuickDrawnBorder` 在内容项中放置一个 z 值最大的透明 `QQuickRectangle`，关闭边框的 `pixelAligned` 以保留小数宽度。Qt Quick 的命中测试只考虑具有角色的元素，因此该项不参与命中测试。在窗口的绘制事件中绘制边框的做法被否决，因为窗口的子控件会覆盖它。

在 Windows 11 上，即使关闭系统边框，DWM 轮廓此前仍会遮挡客户区最外侧的像素。模块通过 `PlatformBackend::setDrawnBorderVisible()` 报告自绘边框的可见性。仅在自绘边框可见时设置 `DWMWA_COLOR_NONE`。隐藏边框或从有效的 HWND 分离时恢复 `DWMWA_COLOR_DEFAULT`。普通 `QWindow` 没有自绘边框。

此前分别绘制四条直边，在 DWM 的圆角裁剪区域内会留下缺口。Widgets 使用奇偶填充规则绘制两个圆角矩形之间的区域。Quick 使用矩形元素的边框。Win32 后端将 Windows 半径（默认和圆角为 8，小圆角为 4）乘以窗口 DPI，再除以 96 和 Qt 设备像素比，得到 Qt 坐标中的半径。计算依据为当前 HWND 上最后一次成功应用的偏好。直角、贴靠窗口和其他后端的半径为 0。

### 平台说明

Windows 后端保留自己的窗口过程，不使用 `Qt::ExpandedClientAreaHint`。以 Qt 6.12.1 为准，该提示会创建一个独立的分层标题栏窗口，按钮固定右对齐，命中测试固定，鼠标事件为合成事件，无法承载应用程序的标题栏。Qt 根据 `QStyleHints::colorScheme()` 以及窗口的调色板与标志设置 DWM 的深色边框，并在配色方案变化时刷新。强调色变化后，Windows 会把边框绘制成未启用深色边框的样子，直到该属性被再次写入，而 Qt 在这种情况下不会写入。因此 `Win32FrameAppearance::reapplyDarkFrame()` 在 `WM_THEMECHANGED`、`WM_SYSCOLORCHANGE` 与 `WM_DWMCOLORIZATIONCOLORCHANGED` 之后再次写入已启用的深色边框。早先的实现只根据配色方案计算该值，对于浅色调色板和无边框窗口，结果与 Qt 的判断不同。现在该函数改为读取属性，只写回已启用的值。进程的菜单主题通过 `SetPreferredAppMode()` 遵循配色方案。`Win32Backend` 实现 `Windows10Border`，各模块的边框组件通过 `qobject_cast` 找到它，使测试可以用自己的后端替换边框。

`Win32HitTest` 在客户区物理坐标系内计算缩放边、角点、按钮代码和受尺寸约束的命中结果。`Win32NonClientFrame` 负责原生查询、`DefWindowProcW` 调用和附着检查。`Win32CaptionInput` 记录命中结果。原生外边框和自绘内边框在缩放方向受限时需要不同的返回值。

普通窗口附加和移除装饰时保留原生客户区尺寸与窗口外框左上角的位置。原先保留外框尺寸会使客户区高度增减一个标题栏的高度。关闭系统边框时，`QWindowsWindow::getSizeHints()` 使用旧边距计算尺寸约束，还会阻止固定尺寸窗口调整外框。Qt 在处理完 `WM_NCCALCSIZE` 后才更新边距，因此转换外框时使用 `SWP_NOSENDCHANGING`，避免按旧边距检查尺寸。

在 Qt 6.12.1 中，`QWindowsWindow::setWindowFlags_sys()` 在调整窗口 Z 序之前重建原生样式。该操作曾导致 `WS_SYSMENU` 恢复，或使 Quick 窗口失去默认的标题栏与按钮样式。执行默认的 `StayOnTop` 动作时，`Win32Backend` 在 `WM_STYLECHANGING` 中保留框架样式位，直到 `QWindow` 存储新标志。因此，`flagsChanged` 处理函数中对窗口标志的后续修改仍然生效。

Cocoa 后端依靠 Qt 实现全尺寸内容视图与透明标题栏。Qt 把 `Qt::ExpandedClientAreaHint` 映射为 `NSWindowStyleMaskFullSizeContentView`，把 `Qt::NoTitleBarBackgroundHint` 映射为 `titlebarAppearsTransparent`，并在每次窗口标志变化时重新写入二者。Qt 从不隐藏标题文字，因此 `NSWindowProxy` 自行设置 `titleVisibility`，并在全屏模式下显示标题。`QNSView` 只对不透明窗口的 `mouseDownCanMoveWindow` 返回 NO，对半透明窗口（每种特效都需要）返回 YES，因此 Cocoa 后端存在期间，`CocoaProcessHooks` 替换这一个方法。

macOS 上的 Qt Widgets 宿主显式关闭窗口的 `Qt::WA_ContentsMarginsRespectsSafeArea`。Qt 6.10 及之后的版本只在 `QWidget::create()` 中为顶层控件设置该属性，除非它被显式设置过；早先的实现在原生窗口存在之前清除该属性，清除结果在创建时丢失。Qt 6.9 为每个控件设置该属性，因此处理器还在 `#if QT_VERSION < QT_VERSION_CHECK(6, 10, 0)` 下清除后代控件的该属性。Qt 6.9 的分支已在 Qt 6.9.3 上随 `tests/cocoa/` 的测试运行。

## 构建系统

### 构建入口

[顶层 CMake 工程](../CMakeLists.txt)定义构建选项并引入构建函数。[ConfigureQt.cmake](../cmake/ConfigureQt.cmake)在所有目标的公共父目录中查找 Qt，根据模块清单计算继承的依赖，并将安装包所需的 Qt 版本限定在构建所用的次版本内。库使用的 Qt 私有接口可能随次版本变化。[src/conf.cmake](../src/conf.cmake)定义库的构建与安装路径。仅在库和示例的源码目录内调用 `qt6_standard_project_setup()`，以保留父工程的 Qt 策略。

CMake 和原生 qmake 共用[集成元数据模板](../share/integration.ini.in)。各构建系统按已启用的模块提供路径、库名和编译定义。xmake 和 Meson 在源码构建和安装包集成中均使用[构建模式映射](../share/configurations.ini)。

| 入口 | 实现约束 |
|---|---|
| CMake | 构建树与安装树的目标通过各自的接口路径传递模块初始化源码。根据已启用目标和相对安装目录生成消费者元数据。 |
| 原生 qmake | 各库通过 `qmake/headers.pri` 生成转发头。Core 通过 `qmake/install.pri` 生成安装元数据。Quick 向 `qmltyperegistrar` 传入 Core 的元类型。静态库的使用方编译 `quickresource.cpp` 以保留合并的 QML 资源。 |
| MSBuild | Visual Studio 生成器生成工程依赖图。各安装配置分别导入准确的链接文件名和初始化源码。将 `Default` 视为未指定语言标准，避免使用早于 C++20 的模式。 |
| xmake 与 Meson | 两者均通过 CMake 和 Ninja 构建正式目标。Meson 传入暂存前缀时清除 `DESTDIR`，避免重复应用暂存目录。 |
| CPack 与 vcpkg | 独立归档使用 CMake 安装规则。端口分离 Debug 和 Release 库，省略假设只有一个库目录的集成文件。 |

`base` 指定直接依赖的 QWindowKit 模块。各模块的 `qt` 只列出新增的 Qt 库，`private` 只列出新增的私有头文件依赖。编译时先解析基础模块，静态链接时按相反顺序排列库。CMake 与原生 qmake 使用[同一模板](../share/qmake/qt_lib.pri.in)生成安装用模块描述文件。原先手写的 Quick 描述文件遗漏了对 Qt Qml 的直接依赖。

命令、构建选项与应用示例见[构建与安装](./UserManual.zh-CN.md#构建与安装)。

### CMake 函数的组织

每项可复用的构建功能在 `cmake/` 下使用单独的文件，由顶层 `CMakeLists.txt` 显式引入。安装包的使用方通过导出目标和包配置文件集成。

库模块的构建文件负责声明目标和调用公共函数。函数与宏的定义放在 `src/CMakeLists.txt` 和各模块构建文件之外。

### 生成文件

生成文件内容不变时保留时间戳。批量生成头文件时，先比较已有内容再写入。整体替换目录会破坏其他生成文件并触发无关编译。

[文档目标](../cmake/AddDoxygenDocs.cmake)在 C++ 语言上下文中求值目标的头文件搜索路径和宏定义。额外按 RC 语言求值曾导致同一配置生成内容冲突的 Doxyfile。[参考文档索引](./doxygen/Reference.md)的本地链接仅指向参与构建的页面。Doxygen 各图片搜索目录中的文件名须唯一。

### CMake 文件头

版权和 SPDX 行后使用方括号注释，说明调用语法、默认值、约束、副作用和依赖。格式见 [AddWinRC.cmake](../cmake/AddWinRC.cmake)。

### 参数解析

`cmake_parse_arguments` 之前以 `set(options ...)`、`set(oneValueArgs ...)`、`set(multiValueArgs ...)` 三行声明关键字，再以 `"${options}" "${oneValueArgs}" "${multiValueArgs}"` 传入。函数与宏均适用。前缀一律为 `FUNC`。`FUNC_UNPARSED_ARGUMENTS` 非空时以 `FATAL_ERROR` 拒绝，必需参数缺失时同样报错，原因见「已知问题」中关于 `cmake_parse_arguments` 的条目。描述二进制文件的函数 `qwk_add_win_rc()`、`qwk_add_win_manifest()` 与 `qwk_add_mac_bundle()` 通过 `qwk_parse_application_info()` 解析参数并应用默认值，Windows 的两个函数通过 `qwk_get_four_part_version()` 补齐版本号。

### 选项与赋值

选项定义在根目录的 `CMakeLists.txt` 中，使用 `QWINDOWKIT_` 前缀。默认值必须使不传任何参数的配置保持原有行为。

函数和不显然的赋值上方须写明其作用，以及不能使用默认值的理由。`src/conf.cmake` 中的每一处显式赋值都附有理由，删除之前须先阅读该注释。

作为参数的变量展开须加引号。configure 期写入磁盘的路径不含生成器表达式。`qwk_link_qt_private` 中不调用 `find_package`。判断平台而非编译器。理由见「已知问题」。

### 编译与链接参数

[ConfigureBuildFlags.cmake](../cmake/ConfigureBuildFlags.cmake)定义适用目标、配置筛选条件及编译和链接选项。所有子目录创建目标后再应用这些设置。项目自身的诊断选项保持私有。使用方继承语言标准和静态库宏等接口要求。

- 按源码语言限制编译选项。向 Windows 资源编译器传递 C++ 选项可能导致编译失败。
- 区分平台 ABI 和编译器选项语法。面向 MSVC ABI 且使用 GNU 风格驱动的 Clang 仍使用 Windows 链接器。
- 相同代码折叠可能使不同函数具有相同地址。不要以函数地址区分无关函数的身份。
- 模块清单中的弃用阈值决定项目源码可用的 Qt 声明。阈值须与支持的 Qt 版本范围一致。
- 即使使用 `/external:W0`，MSVC 19.52 仍对 Qt 6.12.1 模板中不可达的后备代码报告 C4702。Debug 编译与链接时代码生成均可触发该警告。使用此版本编译器时，项目目标的私有选项 `/wd4702` 禁用该警告，作用范围包括项目自身的源文件。
- 在 MSVC 19.52 下，Qt 6.11.0 的 `qarraydata.h` 触发 C5240。qmake 与 MSBuild 使用方测试按 CMake 的方式将 Qt 的头文件目录标为外部依赖。QWindowKit 的头文件和使用方源码保留项目警告级别。
- macOS 上的死代码去除只有 `-Wl,-dead_strip`，因为 Mach-O 链接器无需独立的段即可移除未被引用的符号。以 MSVC ABI 为目标、使用 GNU 命令行的 Clang 以 lld-link 链接，因此使用 `-Wl,/OPT:REF` 而非 `-Wl,--gc-sections`。
- 静态库与对象库不使用链接时优化，因为安装出去的归档或目标文件中若含有优化器的中间代码，只能由相同版本的编译器链接。死代码去除的参数限于同样的目标类型。
- `check_ipo_supported` 在配置期检查编译器与链接器是否支持链接时优化。检查失败时，配置输出原因，并在不使用链接时优化的情况下继续。 MinGW GCC 15.1 的链接时优化插件无法读取 Qt 为 QML 类型注册指定的大型 COFF 目标文件，导致 `qml_register_types_QWindowKit()` 未定义。仅在启用链接时优化的配置中改用标准 COFF。MinGW GCC 的链接时优化采用单分区，因为本机工具链串行执行多个 LTRANS 任务并报告警告。
- 这些参数取决于命令行语法而非平台，因此该函数判断 `MSVC`，CMake 对所有使用 cl 命令行的编译器（包括 clang-cl）都设置该变量。这是「判断平台而非编译器」这一规则的例外。
- Unix 平台上 Release 与 MinSizeRel 的二进制文件由链接器剥离符号，而不是由 `cmake --install --strip` 剥离，使构建树与每种安装方式得到相同的二进制文件，并且 Mach-O 链接器写入的签名保持有效。`--strip-all` 保留 ELF 文件的动态符号表，`-x` 保留 Mach-O 文件的导出符号。静态库保留其符号，因为使用方要链接它们。Debug 与 RelWithDebInfo 保留调试信息，CI 在打包制品时把调试信息移到单独的文件中。 MinGW 运行库的启动对象曾将 DWARF 引入 Release 与 MinSizeRel。链接器通过 `--strip-debug` 移除这些信息。
- 由 MSVC 编译的静态库得到以库文件命名、位于库输出目录中的编译器程序数据库。对象库（例如静态 QWKQuick 的 QML 资源）得到以目标命名、位于同一目录中的编译器程序数据库。CMake 未规定编译器程序数据库的默认名称与目录，没有该设置时无法在构建树中定位静态库或对象库的调试信息。`COMPILE_PDB_NAME` 自 CMake 4.1 起才接受生成器表达式，因此调试后缀通过 `COMPILE_PDB_NAME_<CONFIG>` 为每个配置分别设置。 即使指定 `/Zi`，clang-cl 仍将 CodeView 符号和类型嵌入目标文件。静态库与资源对象不依赖编译器程序数据库。
- 在 macOS 上，调用方未设置部署目标时，`src/conf.cmake` 把 `CMAKE_OSX_DEPLOYMENT_TARGET` 设为 Qt 的 `QT_SUPPORTED_MIN_MACOS_VERSION`，与 qt-cmake 的做法一致。直接 `find_package()` Qt 时部署目标保持为 SDK 的版本，库因此只能在该版本的 macOS 上运行。qmake 使用方测试以 Qt mkspec 的版本为目标，其链接器以警告报告这一不一致。
- 导入的 Qt 目标的包含目录是系统目录，`qwk_link_qt_private` 的私有头回退目录同样以系统目录加入，使 Qt 头文件中的警告不被报告为错误。

安装 RPATH 以相对于二进制文件的路径定位 `CMAKE_INSTALL_LIBDIR` 中的库，使安装树可以整体移动。动态库在 ELF 平台上得到 `$ORIGIN`，在 macOS 上得到 `@loader_path`，因为项目的库安装在同一个目录中。可执行程序得到从 `CMAKE_INSTALL_BINDIR` 到 `CMAKE_INSTALL_LIBDIR` 的路径，macOS 应用程序包中的可执行程序得到从 `Contents/MacOS` 出发的路径。安装 RPATH 不含 Qt 的目录，因为构建时无法得知 Qt 在目标机器上的位置。父项目或缓存中定义的 `CMAKE_INSTALL_RPATH` 优先。构建树保留 CMake 的绝对构建 RPATH。

与配置相关的目标设置使用 `$<CONFIG>`。基础输出目录不含生成器表达式，以便多配置生成器追加配置名。

这些设置是目标属性与目标选项，而非根目录 `CMakeLists.txt` 中的全局变量与全局参数，使以子目录方式加入 QWindowKit 的父项目保留自己的设置。根目录的 `CMakeLists.txt` 设置库的命名约定与默认构建类型。Visual Studio 的参数表要求大写的 `/MANIFEST:NO`。`qwk_add_win_manifest` 追加的 `/MANIFEST` 为可执行程序启用自定义清单。此前仅通过链接参数传入清单，Qt 在目标源文件中检测不到清单，会生成第二份清单并造成程序集标识冲突。现在清单作为目标源文件加入。

可见性预设同时为 C、C++、Objective-C 与 Objective-C++ 设置。在 Apple 平台上，根目录的 `CMakeLists.txt` 启用 OBJCXX 语言，因为 `.mm` 源文件是 Objective-C++。未启用该语言时，CMake 以 C++ 的规则编译 `.mm` 源文件，而父项目的 `enable_language(OBJCXX)` 会改变它们的编译方式。MSVC 只导出标记为 `__declspec(dllexport)` 的符号。MinGW 得到 `-fvisibility=hidden` 与 `-fno-keep-inline-dllexport`，并且只要至少有一个符号被标记，其链接器就只导出被标记的符号。符号只通过「导出宏」中所述的导出宏导出。

### 安装布局

所有应用集成路径均从[安装布局](./UserManual.zh-CN.md#安装的文件)推导。[包测试](../tests/buildsystems/package/README.md)覆盖头文件可见性与组件解析。

动态库带有项目的版本号，并以主版本号作为 SONAME，例如 ELF 平台上的 `libQWKCore.so.2` 与 macOS 上的 `libQWKCore.2.dylib`，并有从不带版本号的名称指向它们的链接，qmake 文件的 `-l` 选项与 CMake 包都通过这些链接解析库。Windows 上的 DLL 名称不含版本号。`.github/scripts/package.py` 在分离调试信息时跳过这些链接。

## C++

### 通则

- 命名空间为 `QWK`。
- 采用[环境要求](./UserManual.zh-CN.md#环境要求)规定的 Qt 与 C++ 基线。无需为不支持的版本设置兼容分支。
- 每个类只承担一项职责。协调多项关注点的类（例如后端或窗口外框的私有类）把它们作为独立组件持有，而不是在自身中直接实现。
- 头文件在版权注释与文件注释之后以 `#pragma once` 开头，不使用包含保护宏。MSVC、Clang 和 GCC 都支持该指令，而保护宏的唯一性只能手动维护。`qwk_generate_config_header()` 同样在生成的 `qwkconfig.h` 中写入该指令。
- 平台相关的实现放在各自的文件中，不在一个文件中堆积 `#ifdef`。跨平台共用的小型组件放在 `src/core/shared/`。
- 代码格式以 [clang-format 配置](../.clang-format)为准。
- `const char *` 与 `std::string` 中的文本统一采用 UTF-8。使用 `QString::fromUtf8()` 解码，使用 `QString::toUtf8()` 编码。诊断消息的临时指针使用 `qUtf8Printable()`，有效期截至当前完整表达式结束。二进制数据保留在 `QByteArray` 中。
- 字符串字面量使用 `u"..."_s`（`QString`）、`u"..."`（`QStringView` 或直接比较）和 `"..."_ba`（`QByteArray`）。源文件在包含指令后引入 `Qt::StringLiterals` 命名空间。头文件仅在使用字面量运算符的函数体内引入该命名空间，避免影响包含该头文件的其他文件。
- 实现中忽略的参数或变量，以及在某些平台或配置下不被使用的参数或变量，声明为 `[[maybe_unused]]`。不使用 `Q_UNUSED`，因为该属性属于声明本身，后续修改使用该名称时仍然正确。
- 返回值即其唯一目的的函数声明为 `[[nodiscard]]`，例如访问函数、查询函数、转换函数与比较运算符，公共头文件也是如此。调用方也可能为其副作用而调用的函数不加该属性，例如创建窗口外观的 `of()`、事件过滤器以及由父对象持有其结果的工厂函数。该属性位于导出宏和其他说明符之前，位于 `Q_INVOKABLE` 之后。C++20 由 `operator==` 合成 `operator!=`，因此不定义 `operator!=`。
- 仅在回调销毁对象之后才执行的分支标记为 `[[unlikely]]`，例如回调之后对 `QPointer` 或存活令牌的检查失败的分支。平台在少数情况下传入空指针时的检查分支也是如此。互补的分支不加 `[[likely]]`，因为一个提示已经确定了可能的路径。被不变式排除的分支以 `Q_UNREACHABLE()` 结束，函数需要返回值时以 `Q_UNREACHABLE_RETURN()` 结束。针对公共枚举的 `switch` 保留处理无效值的 `default` 标签，因为 QML 与类型转换会传入任意整数。针对私有枚举的 `switch` 列出每个枚举值且不使用 `default` 标签，使 `-Wswitch` 报告新增的枚举值。项目中没有终止进程或总是抛出异常的函数，因此 `[[noreturn]]` 没有用处。
- 最小值、最大值、限定范围与绝对值使用 `std::min<T>()`、`std::max<T>()`、`std::clamp()` 与 `std::abs()`。显式模板实参使源文件在未定义 `NOMINMAX` 时编译（例如在其他项目的 unity 构建中）也不会被 `windows.h` 的宏 `min` 与 `max` 替换，因为函数式宏只在紧跟括号时展开。`(std::min)()` 形式同样能保护调用，但 clang-format 会把它当作类型转换并插入空格。限定范围前必须保证下界不大于上界。窗口尺寸约束冲突时以最小尺寸为准。Qt 6 的 `qBound()` 同样要求上下界顺序正确。
- 包含指令按以下顺序分块，块之间以空行分隔：源文件自身的头文件、Qt 头文件、以尖括号包含的 QWindowKit 头文件、C++ 标准库、以引号包含的本地头文件、平台头文件。Qt 或 QWindowKit 头文件所依赖的平台头文件位于 Qt 头文件之前，例如 `cocoabackend.mm` 的 Cocoa 头文件。公共类的 Qt 头文件使用 CamelCase 形式，这是面向 Qt 使用者的形式。Qt 框架检查清单中的小写形式适用于 Qt 自身的模块。
- 以值列表初始化的局部变量或数据成员使用 `=` 初始化，例如 `RECT rect = {};`，因为复制列表初始化拒绝 explicit 构造函数与窄化转换。构造函数为 explicit 的对象使用直接初始化，例如 `QEvent event{QEvent::User};`。
- macOS 的判断使用 `Q_OS_MACOS`。Qt 6.12 弃用了 `Q_OS_MAC`，由于警告视为错误，该弃用警告是错误。
- 没有构造参数的全局静态对象以 `Q_GLOBAL_STATIC_WITH_ARGS(<类型>, <名称>, ())` 声明，这是 `Q_GLOBAL_STATIC(<类型>, <名称>)` 的展开结果。`Q_GLOBAL_STATIC(<类型>, <名称>)` 不向该宏的可变参数传入任何参数，Apple Clang 21 在 `-Wpedantic` 下将其报告为 `-Wvariadic-macro-arguments-omitted`。
- 窗口状态由所属对象保存。进程级注册表用于宿主解析、后端选择和原生钩子。生命周期与 Qt 应用绑定的对象使用 `Q_APPLICATION_STATIC`，包括 Quick 鼠标事件过滤器。
- 只在部分平台使用的标识符，在与其使用处相同的预处理条件中声明，因为 `-Wunused` 会在其他平台上报告该声明。

### 类与元对象系统

- 不支持派生的类声明为 `final`。公开类及其 PImpl 实现通过受保护的构造函数支持派生。测试需要继承的基类须允许派生。
- 每个属性都声明 `FINAL`，除非派生类会重新定义该属性。`FINAL` 防止派生类中的同名属性遮蔽该属性，并使 QML 工具能在编译期解析该属性。
- 既不拷贝也不移动的类声明 `Q_DISABLE_COPY_MOVE`，派生自 `QObject`（其本身已禁止拷贝）的类也不例外。`ChromeSettings` 这类值类型和以花括号初始化的聚合体除外，因为该宏删除拷贝操作并取消聚合初始化。该宏声明了构造函数，从而抑制隐式默认构造函数，因此没有其他构造函数的类以 `= default` 声明默认构造函数。
- 析构函数在类中声明，在源文件中 out-of-line 定义，`= default` 也不例外。每个多态类和每个 `QObject` 都声明析构函数，因为此类类型的隐式析构函数是内联虚函数。没有源文件的头文件需补充一个源文件，例如 `systemwindow.cpp` 和 `windows10borderhandler.cpp`。非多态的可平凡析构数据类型（例如 `BackendDescriptor` 和动态解析函数的函数表）、测试中的聚合体以及类模板保留隐式析构函数。
- 直接或间接派生自 `QObject` 的每个类都声明 `Q_OBJECT`，每个 gadget 都声明 `Q_GADGET`。缺少该宏时，`metaObject()` 报告基类，`qobject_cast` 与 `findChildren()` 把基类的每个对象都当作该类的对象。定义在源文件中的此类类在文件末尾包含生成的 `<file>.moc`。
- 每个枚举都声明其底层类型，使后续新增的枚举值不会改变该类型的大小。`QObject` 或 gadget 的枚举，以及代码与整数组合使用的位掩码，与 Qt 一样不限定作用域。其他枚举使用 `enum class` 限定作用域。因此 clang-tidy 的 `cppcoreguidelines-use-enum-class` 与 `performance-enum-size` 检查不适用于元对象系统的枚举，QMetaEnum 与 QML 将这些枚举的值作为 `int` 处理。
- `QObject` 或 gadget 中的每个枚举都以 `Q_ENUM` 注册。值会组合使用的枚举以 `Q_DECLARE_FLAGS` 声明其标志类型，以 `Q_FLAG` 注册该标志类型，并在类之后以 `Q_DECLARE_OPERATORS_FOR_FLAGS` 声明运算符。
- 使用 `Q_DECLARE_METATYPE` 声明没有自动元类型信息且需存入 `QVariant` 的类型。使用函数指针连接信号与槽。按名称解析的类型仍须在运行时注册。`WindowChrome` 在库初始化时通过 `QMetaEnum::metaType().registerType()` 注册所有枚举。

### PImpl

公有头文件中的每个导出类都采用 Qt 形式的 PImpl：

- QWindowKit 公开继承层次的根类声明 `Q_DECLARE_PRIVATE(Class)`，以受保护的 `const std::unique_ptr<ClassPrivate> d_ptr` 持有私有对象。在可见完整私有类型的源文件中定义析构函数。
- `protected` 构造函数 `Class(ClassPrivate &d, ...)` 接管私有对象的所有权并设置 `d.q_ptr`。公有构造函数委托给它，使派生类可以提供派生的私有类。该构造函数可以用一个实参调用时声明为 `explicit`。
- 派生的公有类为自己的私有类声明 `Q_DECLARE_PRIVATE`，该私有类派生自基类的私有类。派生的公有类不持有自己的 `d_ptr`。
- 私有实现类在模块的 `_p.h` 文件中声明，各自声明 `Q_DECLARE_PUBLIC(Class)` 并禁用复制。根类提供受保护的 `q_ptr` 和虚析构函数。`TitleBarPrivate` 曾将 `q_ptr` 声明为私有成员，导致派生实现中的 `Q_DECLARE_PUBLIC` 无法访问该指针。派生实现复用 `q_ptr`，并以 `override` 声明析构函数。
- 私有类是普通类，不是 `QObject`。需要 `QObject` 时，由私有类持有的辅助对象接收信号或事件。
- 公共类持有自己的 `d_ptr`，不复用 `QObject::d_ptr`，因为派生自 `QObjectPrivate` 的私有类会使 QWindowKit 私有类的布局依赖 Qt 的私有类，而 Qt 的私有类在 Qt 的次版本之间会变化。
- 派生自 `QObject` 的公共类在类外以 protected 方式覆盖 `event()`，即使只转发给基类，使后续版本无需改变二进制接口即可处理事件。
- 其他实例数据和私有辅助函数全部放在私有实现类中。公有头文件不含访问私有类的内联代码。
- 会被复制和修改的值类型（例如 `ChromeSettings`）把数据放在 `QSharedDataPointer` 中，使副本在其中一个修改之前共享数据。设置函数在调用非 const 访问之前通过 `constData()` 比较值，因为非 const 访问会分离共享数据。 `ChromeSettings::Data` 的定义和全部访问函数的实现均位于 `chromesettings.cpp`，因此其他模块无需依赖共享数据的布局。

没有安装接口的内部类无需再增加一层 PImpl。`ChromeAttachment` 等组件通过 `m_owner` 借用所属对象的私有实现。声明为 `final` 的 QML 附加对象 `QuickChromeAttached` 通过私有的 `d_ptr` 持有状态。待应用的赋值和窗口绑定随私有实现对象一次分配。仅在值类型需要共享副本并独立修改时使用共享数据。

### 导出宏

导出宏定义在各模块的 global 头文件中。`qwk_add_library` 根据大写模块名生成宏前缀。库目标私有定义 `<前缀>_LIBRARY`，静态库目标还公开定义 `<前缀>_STATIC`。

| 模块 | 头文件 | 导出宏 | 编译定义 |
|---|---|---|---|
| QWKCore | `src/core/qwkglobal.h` | `QWK_CORE_EXPORT` | `QWK_CORE_LIBRARY`、`QWK_CORE_STATIC` |
| QWKWidgets | `src/widgets/qwkwidgetsglobal.h` | `QWK_WIDGETS_EXPORT` | `QWK_WIDGETS_LIBRARY`、`QWK_WIDGETS_STATIC` |
| QWKQuick | `src/quick/qwkquickglobal.h` | `QWK_QUICK_EXPORT` | `QWK_QUICK_LIBRARY`、`QWK_QUICK_STATIC` |

公开 QObject 元对象，或跨模块多态使用需要虚表和类型信息时，导出整个类。其他情况只导出跨模块调用或测试所需的成员。私有实现类仅在其他库需要其符号时导出。两个界面模块都派生自 `Windows10BorderHandler`，由 Core 导出唯一实现可避免静态构建中的重复定义。

### 私有头文件

私有头文件使用 `_p.h` 后缀。跨模块代码和测试通过构建树中的 `<module>/private/` 转发头引用它们。`WindowChromePrivate` 和 `PlatformBackend` 等导出的私有符号不提供公开兼容性保证。

### 编译期开关

导出的功能开关统一在[模块清单](../src/modules.json)中定义。[CMake](../src/CMakeLists.txt) 使用选项值。[原生 qmake](../src/core/core.pro) 在 `CONFIG` 包含对应的 `qmakeToggle` 时将默认值取反。通过 `qwkglobal.h` 中的 `QWINDOWKIT_CONFIG` 判断开关。启用和禁用两种状态均有宏定义，`#ifdef` 无法区分。

### 静态分析

按所有权、语言规则和 ABI 约束逐项评估诊断。局部例外只适用于已核对的代码。

- 判断内存泄漏前，检查 QObject 父子所有权和延迟删除。注册表保存非拥有型元素指针时，检查销毁信号的连接。
- 保留元对象枚举值、显式底层类型和导出布局。为减少填充或缩小枚举而修改布局之前，须审查 ABI。
- `Q_DISABLE_COPY_MOVE` 声明已删除的特殊成员函数。显式构造函数可能要求直接初始化。修改前检查宏展开后的声明。
- 应用可能在两次事件之间修改尺寸约束，因此在输入处理路径中读取约束。简化 QML 控件前，检查可视裁剪、指针处理器和无障碍动作。

## 命名

| 对象 | 规则 | 示例 |
|---|---|---|
| 构建函数 | `qwk_` 前缀，包括只供 `cmake/` 中其他文件使用的工具函数 | `qwk_add_win_rc` |
| 文件内部的构建函数 | `_qwk_` 前缀，只在定义它的文件内调用 | `cmake/ConfigureBuildFlags.cmake` 的 `_qwk_configure_build_flags_collect` |
| 选项与缓存变量 | `QWINDOWKIT_` 前缀 | `QWINDOWKIT_BUILD_QUICK` |
| 预处理宏 | 按模块分前缀 | `QWK_CORE`、`QWK_WIDGETS`、`QWK_QUICK` |
| 类 | 大驼峰。公开类的私有实现使用 `Private` 后缀。 | `WidgetChromePrivate` |
| 成员 | 小驼峰 | `effectCornerRadius` |
| 返回值的函数 | 以返回值命名，不带前缀 `get`。Windows API 封装保留原函数名。 | `titleBarHeight()`、`isWindowsBuildOrGreater()` |
| 私有头文件 | 以 `_p.h` 结尾 | `widgetchrome_p.h` |
| `cmake/` 中的文件 | 大驼峰，以功能命名 | `AddWinRC.cmake` |
| 文档 | 大驼峰或仓库约定名称。语言后缀见[仓库约定](./AGENTS.zh-CN.md#文档职责)。 | `UserManual.zh-CN.md`、`CHANGELOG.md` |

## 注释

- 公开接口的每个声明都在其公开头文件中、紧贴声明的上方带有文档注释，使注释在安装后的头文件与 IDE 的提示中可见。公开接口指安装的头文件。Doxygen 解析这些注释并发布参考文档。
- 私有头文件或源文件定义的类、结构体、函数、常量与变量同样带有文档注释，除非其名称与签名已完整说明其用途。没有头文件声明的实体，注释放在源文件中定义的上方。Doxygen 不发布这些注释。
- 文档注释是 `/** ... */` 块，使用 Doxygen 命令 `@brief`、`@param`、`@return`、`@sa`、`@note`、`@warning`，以及成对的 `@code` 与 `@endcode`。类、枚举、每个枚举值、每个函数（包括信号）、每个宏与每个属性都有文档注释。函数的 `@brief` 以动词开头，`@return` 写明每种情况下的返回值。布尔查询写作「返回是否……」（Returns whether ...）。`.cpp` 文件中不写公开接口的文档注释。
- 超过一行的注释是 `/* ... */` 块。块内每行以 ` *` 开头，每行的星号，包括结尾 `*/` 的星号，与开头 `/*` 的星号位于同一列。不使用连续的 `//` 行。单行注释使用 `//` 或 `/* ... */` 均可。
- 在依赖约束的声明或实现处说明非显然的约束。如果已放弃方案的失效机制仍限制后续修改，须保留该机制。较长的架构理由写入本指南。
- 支持注释的文本格式使用仓库版权与 SPDX 文件头，保留第三方声明。行文遵守[写作规范](./AGENTS.zh-CN.md#文体)。

## 测试

[测试指南](../tests/README.md)规定执行方式与结果判定。[仓库约定](./AGENTS.zh-CN.md)规定证据复用条件。

- 根据实际模块、平台和工具要求注册测试。明确检查对象属于公开契约、实现不变量还是回归行为。
- 独立消费者使用隔离的构建目录。仅在具有显式依赖和资源锁的测试夹具内共享状态。通过测试注册传入路径和配置。
- 为等待、子进程和清理设置时限。断言须能区分目标路径、提前退出、过期可执行文件和空测试集。
- 对新增回归断言，使用失败夹具或在隔离副本中恢复缺陷。负向检查仅覆盖受影响的行为。

## 已知问题

### CMake

- `cmake_parse_arguments` 可能将拼错的关键字并入前一个多值参数。例如，`SOURCES` 后的 `QT_LINK` 曾被解析为文件名。除拒绝 `UNPARSED_ARGUMENTS` 外，还须校验有取值约束的参数。
- 标量展开须加引号。未加引号的列表和重新解析的命令行可能拆分参数。Windows 资源描述曾被截断，因此须同时检查输入字符串与生成的资源。
- `qwk_sync_headers` 只跟踪自身生成的转发头。清空整个目录曾导致 `qwkconfig.h` 被删除并触发无关的重新编译。
- 配置阶段写入文件前须解析路径。`$<CONFIG>` 等生成器表达式用于生成阶段的输出。
- 在目标所属目录或其公共父目录查找 Qt。函数内的 `find_package` 所设变量在函数返回后失效。`src/` 中导入的目标对同级目录不可见。不要在 `qwk_link_qt_private` 内查找依赖。
- **静态构建的 QWKQuick 把 QML 资源的初始化代码放在对象库中。** `qt6_add_qml_module()` 通过 `OUTPUT_TARGETS` 返回这些对象库，使用方直接链接其目标文件。只构建目标 `QWKQuick` 时这些对象库不会被构建，而安装会安装其目标文件，因此静态构建的 qmake 重新配置链中安装失败。为此 `QWKQuick` 依赖这些输出目标。qmake 和 MSBuild 集成编译这些对象目标的初始化源文件。缺少这些文件时，静态使用方虽能链接成功，却无法实例化 `TitleBar`。
- **Qt 对项目查找的每个私有 Qt 模块发出警告。** 静态构建的包配置为归档文件的链接依赖查找私有模块，而使用方并不包含任何私有头文件。`src/QWindowKitConfig.cmake.in` 中的 `_qwk_find_private()` 在该函数的变量作用域中设置 `QT_NO_PRIVATE_MODULE_WARNING`，与 Qt 处理其自身模块依赖的方式相同。使用方的值因此保持不变，自行查找私有模块的使用方仍会收到该警告。该函数只保留查找得到的导入目标，因此包配置检查 `TARGET Qt6::<module>Private` 而非 `_FOUND` 变量。在 `find_dependency()` 前后设置并恢复该变量的做法被否决，因为 `find_dependency()` 在包缺失时的 `return()` 会跳过恢复。
- **在 CMP0156 的 OLD 行为下，CMake 会在链接命令行中重复静态库**，最低版本低于 3.29 时即选择该行为。在静态构建中，同时直接链接 `QWKCore` 并经由 `QWKWidgets` 链接它的目标会得到两次 `libQWKCore.a`，Apple 链接器随即发出 "ignoring duplicate libraries" 警告。根目录的 `CMakeLists.txt` 在该策略存在时将 CMP0156 设为 NEW，从而为 Apple 与 Windows 链接器去除重复项。`tests/buildsystems/` 中的使用方项目同样设置该策略，因为使用方的策略决定其自身的链接命令行，用户手册也为使用方说明了同样的设置。把最低版本范围提高到 3.29 的做法被否决，因为它同时会开启 CMP0155 的 C++20 模块扫描。 Qt 6.9 的目标创建函数曾将该策略重置为 OLD，导致 CMake 4.5 报告弃用警告。因此在同一目录作用域中设置 `QT_FORCE_CMP0156_TO_NEW`。
- **`check_ipo_supported` 拒绝 OBJCXX，`INTERPROCEDURAL_OPTIMIZATION` 也不作用于 OBJCXX 源文件。** `LANGUAGES` 中含 OBJCXX 时，该检查报告 `language(s) 'OBJCXX' not supported`，从而对所有语言都报告不支持。`cmake/ConfigureBuildFlags.cmake` 曾有一个版本传入全部已启用的语言，使整个 Release 构建失去链接时优化，而测试仍然全部通过。只设置该属性时，`.mm` 源文件编译时不带 `-flto`。因此该函数只检查 C++，并为 OBJCXX 源文件显式添加 `CMAKE_OBJCXX_COMPILE_OPTIONS_IPO`。修改该函数后，须统计 `compile_commands.json` 中的 `-flto` 参数加以确认，因为测试无法发现链接时优化的缺失。
- **CMake 的 `file(WRITE)` 在 Windows 上以文本模式写出 CRLF，`file(READ)` 读回时还原为 LF。** 因此生成文件的「读取并比较」在 Windows 上仍然成立，生成的头文件同样是 CRLF。比较两个生成文件的内容时，须对两侧做同样的行尾处理。

### Qt

- 局部 `processEvents()` 循环可能遗留 `DeferredDelete` 事件。检查 `Loader` 元素移除前，用 `QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete)` 处理这些事件。
- Qt Designer 角色键属于标识符。遵循[动态属性规则](./UserManual.zh-CN.md#qt-designer-中的动态属性)，避免 `uic` 翻译角色键。
- **Cocoa 不透明度。** `QNSWindow` 根据表面格式、窗口不透明度和遮罩计算 `isOpaque`。直接写入 `NSWindow.opaque` 无法持久改变结果。特效使用 `backgroundColor` 和半透明表面。
- **`QMainWindow::setMenuWidget()` 会删除被替换的菜单栏。** 接收 `QMainWindow::menuBar()` 的 `TitleBar` 必须在 `setMenuWidget()` 安装标题栏之前接收它，否则菜单栏会被删除。`tst_titlebar` 检查文档规定的顺序。
- **`QWindow::flagsChanged` 自 Qt 6.10 起才存在。** 窗口外框在宿主的显示事件中收敛窗口标志，自 Qt 6.10 起还在 `QWindow` 宿主的每次 `flagsChanged` 时收敛。QML `TitleBar` 在窗口更换、窗口显示以及自 Qt 6.10 起的每次 `flagsChanged` 时读取窗口标志，因为 Qt 6.10 之前对 `flags` 的绑定不会更新，Qt Quick 会以 "depends on non-NOTIFYable properties" 警告报告该绑定。
- **`qobject_cast()` 按地址比较元对象。** 在静态构建中，Qt Designer 插件与 `tst_designerplugin` 各含一份 `QWKWidgets`，插件创建的控件不是测试中那份副本的 `QWK::TitleBar`。因此该测试以 `QObject::inherits()` 检查类名。两份 `QWKCore` 还会把 Cocoa 后端的 Objective-C 类定义两次，Objective-C 运行时报告这些重复定义并使用其中之一。

### C++ 标准库

移动后的 `std::function` 仍可能包含可调用对象。libc++ 下移动小型函数对象曾导致回调重入并重复删除窗口。调用一次性回调前，先用 `std::exchange(callback, nullptr)` 取出并清空回调。

### Windows 工具链

- 在同一个命令解释器中执行批处理环境初始化及依赖该环境的命令。跨 shell 引号处理可能改变参数解析。批处理文件的文本须与目标代码页兼容。
- 对 MSVC 使用方，检查实际生效的 `/Zc:__cplusplus` 和 `/permissive-` 选项。工程默认值可能覆盖导入的属性。

### CI

[工作流](../.github/workflows/ci.yml)固定 Qt 安装工具的版本，因为 aqtinstall 3.3.0 无法解析 Windows 上 Qt 6.12.0 按工具链划分的仓库布局。Apple 工具链须搭配 Qt 支持的 SDK。在支持范围内，早于 6.9.2 的 Qt 版本链接 AGL，而 Xcode 26 已移除该框架。

### 文本处理

遵循[文件编辑规则](./AGENTS.zh-CN.md#代码约定)。替换范围限于目标行，修改后检查差异。同一行多次出现的文本须按匹配次数统计。`git clang-format --diff` 返回非零值可能表示存在格式差异。
