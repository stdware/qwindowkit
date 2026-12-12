<!-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware) -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# 与本仓库协作的约定

**语言：** 简体中文 | [English](../AGENTS.md)

本文件规定仓库级协作、审查和写作规则。实现规范见[开发指南](./Development.zh-CN.md)。

## 平台改动

修改后端前，须将受影响的行为与其他原生后端及 `qtbackend.cpp` 中的 Qt 后端进行比较。保留有明确设计依据的平台差异。

## 文档职责

每个主题只有一个规范来源。涉及其他主题的要求和例外时，引用相应来源。示例用于说明用法，发行说明记录相对指定版本的变化，两者均不另行定义当前契约。

| 主题 | 规范来源 |
|---|---|
| 协作规则 | `AGENTS.md`、`docs/AGENTS.<lang>.md` |
| 详细约定、项目结构、设计理由、已知问题 | `docs/Development[.<lang>].md` |
| 计划、交接、调研与临时分析 | `.cache/claude/YYYY-MM-DD-HHMM-<主题>.md` |
| 待办事项、已知未验证的问题、不测试的内容及其理由 | `docs/TODO.md` |
| 项目概述与其他文档的链接 | `README.md`、`docs/README.<lang>.md` |
| 用户手册：构建、集成、用法、平台行为、故障排查 | `docs/UserManual[.<lang>].md` |
| 从 1.x 到 2.0 的迁移 | [迁移指南](./Migration.zh-CN.md)、`docs/Migration.md` |
| 版本更新日志 | `CHANGELOG.md`、`docs/CHANGELOG.<lang>.md` |
| C++ API 契约 | `src/core`、`src/widgets` 和 `src/quick` 的公开头文件中的 Doxygen 注释 |
| QML 控件与附加接口 | 用户手册的 Qt Quick 一节。与 C++ 共用的窗口行为以 C++ API 契约为准 |
| 测试执行与验收标准 | [测试指南](../tests/README.md)及其引用的各套件规范 |

无语言后缀的英文文件是各译本的原文。所有语言版本须在同一提交中同步更新。`<lang>` 使用 `zh-CN` 等语言标签。根据相应实现核对路径、示例、默认值和标识符。配置值以定义文件为准，无需列出具体数值时引用该文件。

后续工作须记录在 `docs/TODO.md` 或已忽略的 `.cache/claude/` 目录下的带日期笔记中。笔记使用对话语言，标题包含日期。正式文档不收录调查日志、交接记录和中间结果。

## 代码约定

修改代码之前，先阅读 Development.zh-CN.md 的对应章节。

| 修改对象 | 章节 |
|---|---|
| CMake 函数、选项、生成文件、安装布局 | 「构建系统」 |
| C++ 源码、导出宏、编译期开关 | 「C++」 |
| 函数、变量、宏、类与文件的名称 | 「命名」 |
| 注释与文档注释 | 「注释」 |
| 测试 | 「测试」 |
| `sed`、`cmd`、`.bat` 文件、MSBuild 工程 | 「已知问题」 |

以下规则适用于每一次修改：

- **只对改动过的文件运行 clang-format。** 不要手动排版，不要用 `sed -i` 处理整个目录。
- **修改文件前用 `grep -qU $'\r'` 判断行尾**，CRLF 文件改用编辑工具修改，不要用 `sed -i`。
- **私有头文件不安装，但导出的私有类在模块之间共享。** 修改私有头文件会影响其他模块和测试。
- **修改构建系统之后，须将安装树逐文件比对**，不能只确认能够编译。
- **报告新的测试结果前，先确认对应构建的退出码为 0。** 新增或实质改变回归断言时，用已知失败场景确认一次断言有效性。

## 文体

本节适用于注释、文档、README、诊断消息与提交信息。

- **采用正式的技术写作文体。** 注释与文档是规范性文本而非叙述。每句陈述一项事实、约束或理由，不写铺垫、感想和修辞。
- **不拟人。** 代码、文件、格式、程序和测试不作为有意志的主语。用户、作者、调用方等真实行为主体可以作主语。
- **使用术语，不用描述性转述。** 没有通用术语时，首次出现给出定义，之后始终沿用同一名称。
- **标题、分组名和列表标签使用名词或名词短语。** **主语从句不可用**，能用名词短语时一律改用名词短语。**宾语从句少用**，从句比名词短语明显冗长时改用名词短语。**定语从句不设限制。**
- **条件用 if。** `where` 作关系副词时照常使用，作条件状语时写 `if`。判据是该处能否换成 `if` 而意思不变。
- **`one` 回指只用于同一个句子。** 回指前一句或更早句子的名词时，须直接重复该名词。
- **不使用口语短语**，改为准确的书面表达。
- **句子完整。** 不写片段句、逗号粘连句（两个独立分句仅以逗号连接）和反问句。不以 So、And so、Which is why、That is why、Hence 开头叙述因果，改为在同一句中用 because、therefore 表明。不对读者使用第二人称。
- **函数说明以动词开头**（Returns、Sets、Installs、Rejects）。返回值写明每种情况。布尔查询写 Returns whether …。
- 中文文本同样适用以上规则。「不要」「必须」等规范性祈使句不属于口语，照常使用。
- **记录曾经的实现错误。** 一句话说明某处曾经如何实现错误、因此现在为什么必须如此的记述不属于考古式叙述，必须保留，因为它防止同一处再错一次。要删的是与当前实现无关的历史沿革。
- **有明确重要理由而否定的做法同样保留。** 写明被否定的做法、否定的理由，以及当前做法与之的对照。理由不重要、或无法说清理由的，不写。

| 规则 | 不写 | 改写为 |
|---|---|---|
| 不拟人 | says、tells、knows、asks、wants、means、cares、decides、promises、is told，「它说」「它知道」「它不认」「它想要」 | returns、indicates、records、specifies、reports、detects、requires、rejects，「返回」「表示」「记录」「规定」「报告」「拒绝」 |
| 使用术语 | the part of the window that is not drawn by the app | non-client area |
| 使用术语 | the check for what is under the mouse | hit test |
| 使用术语 | the function that gets the messages | window procedure |
| 使用术语 | the header that points at the real one | forwarding header |
| 名词短语作标题 | Why、What it does、How it works | Motivation、Behavior、Rationale |
| 名词短语代替主语从句 | what the caller asked for | the requested geometry |
| 条件用 if | empty where there is none | empty if absent |
| 不使用口语短语 | whatever else、for good、as it stands、on its own、on the way out、at a glance、there and back、is given up on、the rest of why、and all | 准确的书面表达 |
| 中文书面语 | 「别」「搞」「就行」「得（表必须）」「啥」「拿来」「反正」「其实」「说白了」「这玩意儿」 | 书面语 |
| 中文标题 | 「为什么」「怎么做」 | 「动机」「设计理由」「实现方式」 |

## Markdown

- **一段即一行**，不要按 80 或 100 列手动折行。代码块、表格、列表项照常处理。此规则仅适用于 `.md`，C++ 注释仍为 100 列。
- 文件末尾不留多余的空行。

## 提交

- **提交信息不带任何 AI 署名**，不写署名 AI 或工具的 `Co-authored-by`，不区分大小写，例如 `Co-authored-by: Cursor <cursoragent@cursor.com>`、`Co-Authored-By: Claude <noreply@anthropic.com>`（`Claude` 之后可能带有模型名），也不写 `Generated with` 行，例如 `Generated with [Claude Code](...)`。工具可能自动追加此类署名，因此每次提交后以 `git log -1 --format=%B` 检查完整的提交信息，推送之前删除署名。
- **只写一行**，格式为 `<类型>(<范围>): <描述>`，范围可省略，例如 `fix(win32): preserve left-button state when forwarding caption clicks`、`ci: check out submodules recursively`。类型使用 `feat`、`fix`、`refactor`、`style`、`docs`、`build`、`ci`、`test`、`chore`，范围为平台或模块，如 `win32`、`macOS`、`linux`、`core`、`widgets`、`quick`、`example`。描述使用英文、小写开头的祈使句和美式拼写，不写正文。设计理由写在代码注释和 `docs/` 中，不要在提交信息中长篇叙述。
- **一个提交只做一件事。** 同一个文件包含两批改动时，用 `git show HEAD:<path>` 取出旧内容，只叠加其中一批改动后提交，再恢复完整版本，不要为了省去拆分步骤而暂存整个文件。
- 每个提交都必须能够独立构建并通过适用的测试，拆分出的中间状态同样如此。无需仅因拆分提交而重复运行全量测试。
- **未经授权不要 commit，更不要 push。** 修改完成后保留工作区，待作者同意后再提交。

## 判断与沟通

- **复用可靠证据。** 相关代码、依赖、工具链、平台和配置仍然匹配时，引用已有的编译、构建、安装或运行记录。区分历史结果与本次实测。仅复查受影响的行为、缺失的覆盖范围或有冲突的证据。仅在影响广泛、范围难以界定或用户明确要求时才在本地运行全量测试。CI 覆盖范围保持不变。
- **断言之前先验证。** 仅凭公开 API 的文档不能确认运行行为。
- 结果异常或存在争议时，先检查探测方法、前提和证据的适用范围，再判断是否需要重新测量。
- 发现错误时直接更正，并指出原判断的错误所在。`docs/TODO.md` 仅保留未解决的问题和待验证事项。验证通过后删除对应条目及相关说明，不保留结果摘要。部分验证通过时，仅保留待验证的范围和前提条件。
- 不确定时明确说明不确定，不要以推测填补。
- 说明结论适用的平台与配置，区分编译、运行验证和静态审查，列明缺少适用证据的受影响平台。
