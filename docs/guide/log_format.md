# 调试日志内容格式

本文约定 Origin 各模块通过 `ORIGIN_DEBUG_*` 输出的调试日志**正文**格式，即
`[时间][级别][Tid:线程][文件:行号][函数]:` 前缀之后的部分。`Logging` 组件的 `Logger`
业务日志目前不强制套用本规范，但建议保持一致。

## 1. 行结构

错误日志采用**三段式**：行为 + 错误信息 + 定位信息。

```text
[2026-12-25 09:28:23.833][E][Tid: 27996][directory.cpp:93][create_directory]: Create directory failed. code="ERR_FILESYS_NOT_DIRECTORY", message="Target not directory". directory="C:\a=b", recursive=false.
```

- 行为段：`事件名 + 结果`。事件名是动宾短语、首字母大写（如 `Get entry type`、`Open file`、
  `Create directory`）；结果用 `failed.` / `succeeded.` 或具体状态描述；
- 错误信息段：固定以 `code="..."`, `message="..."` 开头，解释失败成因的动态字段（`type`、
  `errno`、失败步骤等）追加在本段；没有 `ErrorCode` 的底层工具可省略 `code`，以
  `message="..."` 开头；成功日志无错误信息，省略本段；
- 定位信息段：调用入参、操作对象等上下文（`path`、`directory`、`recursive` 等）；
  无定位信息时省略本段；
- 每段末尾都加句号 `.`，段间写成 `. `（句号 + 空格）；段内字段之间用 `, `（逗号 + 空格）
  分隔；行末同样以 `.` 结尾，紧跟在最后一个值之后（如 `recursive=false.`、`directory="".`）。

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

- 错误码符号名、枚举名、路径、`message`、空串都按字符串处理：
  `code="ERR_..."`、`type="File"`、`directory=""`；
- 数字和布尔只含 `[0-9a-zA-Z+-.]`，不会与 `, ` 或 `=` 冲突，因此可以裸写；
- 数组/对象目前尚未使用，规则预留给后续结构化字段。

## 4. 转义

容器内无条件按 JSON 字符串规则逐字符转义：

| 字符 | 转义为 |
|---|---|
| `"` | `\"` |
| `\` | `\\` |
| 换行 / 回车 / 制表 | `\n` / `\r` / `\t` |
| 其余 `<0x20` 与 `0x7F` | `\u00XX` |

- 转义是无条件逐字符处理，不做“先判断内容是否需要引号”的条件分支；
- 不需要转义的字符：空格、`,`、`=`、`:`、`/` 和非 ASCII 字节，它们都位于容器内；
- 数组/对象内部按 JSON 标准转义。

## 5. 语义约定

- 失败日志：`{operation} failed. code="ERR_...", message="...", <错误细节字段>. <定位字段>.`；
- 成功日志：`{operation} succeeded. <定位字段>.`（或具体结果，如
  `{operation} succeeded. Directory already exists. <定位字段>.`），使用 TRACE 级别；
- 一次失败只在**失败发生层**记录一条 ERROR；上层（公共入口、复合实现）只透传错误码，
  不再重复记录；
- 成功但结果异常（如入口类型为 `Unknown`）记 WARN，并带 `type` 等字段；
- 错误码用符号名（`code`），可读文案取自错误码表（`message`）；动态系统细节（errno、
  系统错误文本、失败步骤等）作为额外字段追加，不拼进 `message`。

## 6. 解析规则（机器读取）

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

- `origin::format_error_code` 已输出 `code="...", message="..."`，错误段与定位段之间已按
  三段式使用 `. `；
- `origin::format_kv_field`（`origin/common/format/kv.hpp`）已按值类型区分：算术类型（数字、
  布尔）裸写，字符串加引号，但字符串转义尚未实现，需按第 4 节补齐；
- `filesystem` 与 `utils/detail/utf8.cpp` 的日志已按三段式与行末句号对齐；其余模块的旧格式
  日志在各自整改时对齐。
