# 调试日志内容格式

本文约定 Origin 各模块通过 `ORIGIN_DEBUG_*` 输出的**内部调试日志**正文格式，即
`[时间][级别][Tid:线程][文件:行号][函数]:` 前缀之后的部分。

- `debug` 仅供 Origin 内部排查使用，不属于对外 API，格式与字段可以随内部需要调整；
- `logging` 才是对外暴露的日志模块，其 `Logger` 输出的业务日志正文由调用方与
  `PatternFormatter` / `Formatter` 决定，不套用本规范，也不附带 Origin 内部调用栈
  （`LogSource` 只记录调用点信息）；`logging` 模块自身的自诊断仍通过 `ORIGIN_DEBUG_*`
  输出，属于内部调试日志，适用本规范。

> **首要原则：日志面向开发人员阅读。** 正文应让人一眼看懂“哪个操作、结果如何、为什么失败、
> 涉及哪个对象”；下方 KV 字段与分段规则服务于可读性与 grep，机器解析是次要目标，
> 不为了严格可解析牺牲自然的表达。

## 1. 行结构

错误日志推荐采用**三段式**：行为 + 错误信息 + 定位信息（阅读优先，允许按语义自然调整）。

```text
[2026-12-25 09:28:23.833][E][Tid: 27996][directory.cpp:93][create_directory]: Create directory failed: target is not a directory. code="ERR_FILESYS_NOT_DIRECTORY". type="File", directory="C:\a=b", recursive=false.
```

- 行为段：`事件名 + 结果`。事件名是动宾短语、首字母大写（如 `Get entry type`、`Open file`、
  `Create directory`）；需要点明失败原因或子步骤时，写成 `{operation} failed: {reason} failed`
  或 `{operation} failed: {reason}`，原因用名词短语且保留方向信息（如
  `Create directory failed: native path conversion failed`、
  `Construct FileWriter failed: file UTF-8 conversion failed`），不必拆成 `step` 字段；
  结果用 `failed.` / `succeeded.` 或具体状态描述；
- 错误信息段：以 `code="..."` 给出错误码符号名（内部调试日志不附带错误码表文案
  `message`，文案仅供对外展示），解释失败成因的动态字段（`type`、`error_value`、
  `errno`、`system_message` 等）追加在本段；没有 `ErrorCode` 的底层工具可省略 `code`，
  直接列出动态字段；成功日志无错误信息，省略本段；
- 定位信息段：调用入参、操作对象等上下文（`path`、`directory`、`recursive` 等）；
  无定位信息时省略本段；
- 行末以 `.` 结尾（如 `recursive=false.`、`directory="".`）；段内字段之间用 `, ` 分隔；
  段间优先写 `. `，行为段与错误段之间也可用 `, ` 紧接（如 `Open file failed, code=...`），
  以读起来自然为准。

## 2. 字段（KV）

- 形式固定为 `key=value`，解析时以第一个 `=` 作为 key 与 value 的分界；
- key 是代码里写死的字段名，小写 `snake_case`，只含 `[a-z][a-z0-9_]*`；不动态拼接、不做转义，
  因此 key 不需要引号；
- 常用字段名：`code`、`message`、`path`、`directory`、`file`、`recursive`、`type`、
  `path_size` 等；同一含义跨模块保持一致（路径用 `path` / `directory` / `file`，布尔用
  `recursive`）。

## 3. 值的定界

值按**类型**套固定容器，容器由类型决定，不检查内容里是否有空格、`=`、`"`：

| 类型 | 写法 | 示例 |
|---|---|---|
| 字符串 | `"..."`，始终加双引号 | `directory="C:\a=b"`、`code="ERR_FILESYS_NOT_DIRECTORY"` |
| 数字 | 裸写 | `path_size=3` |
| 布尔 | 裸写 | `recursive=false` |
| 数组 | `[...]`，内部按 JSON | `tags=["a","b"]` |
| 对象 | `{...}`，内部按 JSON | `extra={"retry":3}` |

- 错误码符号名、枚举名、路径、`system_message`、空串都按字符串处理：
  `code="ERR_..."`、`type="File"`、`directory=""`；
- 数字和布尔只含 `[0-9a-zA-Z+-.]`，不会与 `, ` 或 `=` 冲突，因此可以裸写；
- 数组/对象目前尚未使用，规则预留给后续结构化字段。

## 4. 转义

> 当前 `origin::format_kv_field` 只加双引号、**不做转义**，字符串值按原样写入；本节规则为
> 需要严格机器解析或后续补齐时的约定，现阶段实现不套用。

容器内无条件按 JSON 字符串规则逐字符转义：

| 字符 | 转义为 |
|---|---|
| `"` | `\"` |
| `\` | `\\` |
| 换行 / 回车 / 制表 | `\n` / `\r` / `\t` |
| 其余 `<0x20` 与 `0x7F` | `\u00XX` |

- 转义是无条件逐字符处理，不做“先判断内容是否需要引号”的条件分支；
- 不需要转义的字符：空格、`,`、`=`、`:`、`/` 和非 ASCII 字节，它们都位于容器内；
- 非法 UTF-8 字节原样保留（`format_kv_field` 不转义、不替换），日志文件按原始字节记录；
- 数组/对象内部按 JSON 标准转义。

## 5. 语义约定

- 失败日志：`{operation} failed. code="ERR_...". <定位字段>.`；需要点明原因或步骤时写成
  `{operation} failed: {reason}. code="ERR_...". <错误细节字段>. <定位字段>.`，子步骤失败
  常用 `{reason} failed`，直接原因用 `{reason}`（如 `source not found`）；
- 成功日志：`{operation} succeeded. <定位字段>.`（或具体结果，如
  `{operation} succeeded. Directory already exists. <定位字段>.`），使用 TRACE 级别；
- 调用链上的每一层（底层 native、`detail/*_impl`、公共入口）失败时可以各自记录 ERROR，
  允许重复（底层被多个上层复用，单条日志难以定位）；日志前缀的 `[文件:行号][函数]` 给出
  当前层位置，同一调用链的多条日志共享错误码与定位字段，按时间顺序串联即可还原调用栈；
- 成功但结果异常（如入口类型为 `Unknown`）记 WARN，并带 `type` 等字段；
- 错误码用符号名（`code`）；内部调试日志通过 `format_error_code_name` 只输出符号名，
  可读文案通过 `format_error_code` / `get_error_message` 供对外展示；动态系统细节
  （`error_value` / `errno`、`system_message` 等）作为额外字段追加。

## 6. 解析规则（机器读取，参考实现）

> 日志以开发人员阅读为先，正文可能带自然语言子句或不同的段间连接符；机器读取时应优先
> 扫描 `key=value` 模式提取字段，不应假设固定段数或强制依赖 `. ` 分段。

1. 去掉日志前缀：最后一个 `]: ` 之后为正文；
2. 去掉行末句号 `.`；
3. 容器外按 `. ` 切段，段内按 `, ` 切分字段；容器内（`"..."`、`[...]`、`{...}`）的逗号、
   句号不切分；
4. 第一段为行为段，其余段为字段列表；
5. 在第一个 `=` 处切分 key 与 value；
6. value 首字符为 `"` 时读到闭合引号，为 `[` / `{` 时读到匹配的闭合括号，否则读到下一个
   `, `、`. ` 或行尾；
7. 容器内按 JSON 字符串/数组/对象规则反转义。

## 7. 与业界格式的关系

- 键值外壳同 **logfmt**（`key=value`），值语法同 **JSON**（字符串带引号、数字/布尔裸写、
  数组/对象用括号）；
- 不采用 logfmt 的“按内容决定是否加引号”，避免实现与输出不稳定；
- 不采用整行 JSON Lines，保留现有文本前缀，便于人工阅读与 grep；后续如需整行 JSON
  可平滑迁移。

## 8. 落地状态

规范定稿后，现有日志需要逐步对齐：

- `origin::format_error_code_name` 输出 `code="..."` 供内部调试日志使用，
  `origin::format_error_code` 输出 `code="...", message="..."` 供对外展示；错误段与定位段
  之间已按三段式使用 `. `；
- `origin::format_kv_field`（`origin/common/format/kv.hpp`）按值类型区分：算术类型（数字、
  布尔）裸写，字符串加引号、不转义（原样输出）；第 4 节转义规则暂未在实现中启用；
- `filesystem`（含 `detail/file_writer_impl.cpp`）与 `utils/detail/utf8.cpp` 的日志已按三段式与
  行末句号对齐；其余模块的旧格式日志在各自整改时对齐。
