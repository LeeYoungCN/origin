# 错误码与错误类别

本文分两部分：

1. Origin 自己的错误码体系（Common 统一错误目录 + 静态表查询）；
2. C++ 标准库的 `std::error_category`（`generic_category` / `system_category`），
   以及它们与 Origin 错误码的对应关系。

## 一、Origin 错误码

### 1.1 编号规则

`ErrorCode` 是 64 位无符号整数，采用“模块号段 + 段内连续”编号：

- `0` 固定为 `ERR_COMM_SUCCESS`，是唯一成功值，也是唯一从 `0` 开始的编号；
- 每个模块预留 100 个编号（段基址 `base` 起，段首 `base` 保留不用）；除成功码外，
  错误码从所属段的 `base + 1` 开始连续追加，段内不得跳号、不得越出段尾；
- 已登记的数值不得修改、删除或复用；
- 新模块从 `400` 起按百档顺序领取空段（`400`–`9999`），并在本文档登记；
- 兜底错误码（`ERR_COMM_SYSTEM_ERROR` / `ERR_COMM_GENERIC_ERROR` / `ERR_COMM_UNKNOWN_ERROR`）
  固定占用 `10000` 起的预留段，排在全表末尾；
- 不再使用 category / id / 保留位拆分，`ErrorCode` 就是全局错误编号。

| 模块 | 段范围 | 段首 | 当前错误码 |
|---|---|---|---|
| COMM | `0`–`99` | `0` 为成功码 | `1`–`8` |
| DATE_TIME | `100`–`199` | `100` 保留 | `101`–`104` |
| FILESYS | `200`–`299` | `200` 保留 | `201`–`214` |
| CONTAINER | `300`–`399` | `300` 保留 | `301` |
| 新模块 | `400`–`9999` | 每百档段首保留 | 按百档顺序领取 |
| 兜底 | `10000` 起 | `10000` | `10000`–`10002` |

错误码不设严重级别：任何非 0 值都表示错误；提示和致命错误分别由日志与异常表达，
不进入错误码。

```cpp
typedef uint64_t ErrorCode;
```

### 1.2 公共错误目录

所有类别的错误码定义统一登记在 `origin/common/error/error_codes.h`，直接给出最终数值；
各模块不再单独提供错误码头，直接包含公共错误目录即可。

```cpp
#define ERR_COMM_SUCCESS       0ULL
#define ERR_COMM_MALLOC_FAILED 1ULL
#define ERR_FILESYS_NOT_FOUND  201ULL
#define ERR_COMM_SYSTEM_ERROR  10000ULL
```

`ERR_COMM_SUCCESS` 的值为 `0`，所有非零值都表示某种错误。通用错误（参数为空、越界、
缓冲区溢出等）只在 Common 登记一份，各模块不复制。三个兜底错误码
（`SYSTEM_ERROR` / `GENERIC_ERROR` / `UNKNOWN_ERROR`）仅在无法确定具体原因时使用，
固定在 `10000` 起的预留段，不参与模块号段的连续编号。

错误码宏按模块保留前缀：`ERR_COMM_*`、`ERR_DATE_TIME_*`、`ERR_FILESYS_*`、
`ERR_CONTAINER_*`。

### 1.3 错误信息

```cpp
#include <origin/common/error/error_message.h>

const char* name = get_error_code_name(errCode);   // "ERR_FILESYS_NOT_FOUND"
const char* text = get_error_message(errCode);     // "Target not found"
const std::string line = origin::format_error_code(errCode);
// code=ERR_FILESYS_NOT_FOUND, message="Target not found"
```

- `get_error_code_name` 返回稳定符号名，适合日志字段和机器匹配；
- `get_error_message` 返回可读文案，适合展示；
- `origin::format_error_code` 输出固定格式 `code=..., message="..."`，是展示层统一出口；
- 三者都按错误码数值查询同一张静态表。成功码（`0`）符号名为 `"ERR_COMM_SUCCESS"`、
  文案为 `"Success"`；未登记的值分别返回 `"ERR_UNKNOWN_CODE"` / `"Unknown error code"`，
  `format_error_code` 还会输出原始数值 `UNKNOWN(0x...)`；
- 返回的 `const char*` 为静态存储期字符串，调用方不需要释放，进程生命周期内有效。

### 1.4 utils 的错误返回

utils 的可失败接口统一返回 `ErrorCode`，错误文本用纯函数获取：

```cpp
#include <cstdio>

#include <origin/common/error/error_codes.h>
#include <origin/common/error/error_message.h>
#include <origin/filesystem/filesystem.h>

const ErrorCode rc = origin::filesystem::create_directory("logs/app");
if (rc != ERR_COMM_SUCCESS) {
    std::printf("failed: %s (code=0x%llx)\n",
                get_error_message(rc),
                static_cast<unsigned long long>(rc));
}
```

需要产出值的接口有两套用法（双 API）：

```cpp
// 1) ErrorCode 版：完整错误信息由返回值给出
std::string text;
if (origin::filesystem::read_text_file("app.conf", text) != ERR_COMM_SUCCESS) {
    // 处理错误
}

// 2) 值返回版：直接拿结果，失败时返回默认值（空串 / 0 / Unknown 等）
const std::string text2 = origin::filesystem::read_text_file("app.conf");
```

同名重载按参数区分：值返回版没有出参，失败语义是"返回默认值"，无法区分具体错误原因；
需要区分时用 `ErrorCode` 版。格式化接口（`format_time_string` 等）同理，值返回版还保留
了 `format` / `time_zone` 的默认值。

注意：

- 错误码只通过返回值传递，库内不再保留 thread-local 错误状态；
- 错误码随返回值传递，异步/协程切换不会丢上下文；
- 需要区分"不存在/权限不足"时，直接比较返回码。

## 二、C++ 标准库的错误类别

### 2.1 三个内置类别

| 类别 | 错误码来源 | 跨平台性 | 典型场景 |
|---|---|---|---|
| `std::generic_category` | C 标准库（`<cerrno>` / `std::errc`） | 完全一致 | 参数无效、文件不存在等通用错误 |
| `std::system_category` | 操作系统（`errno` / `GetLastError()`） | 平台相关 | 系统调用、Win32 API 失败 |
| `std::iostream_category` | I/O 流（`std::io_errc`） | 标准一致 | 流状态错误 |

```cpp
#include <cerrno>
#include <system_error>

std::error_code ec = std::make_error_code(std::errc::no_such_file_or_directory);
if (ec == std::errc::no_such_file_or_directory) {
    // 跨平台比较：推荐用 std::errc 而不是具体 errno 值
}
```

### 2.2 `generic_category` 与 `system_category` 的区别

- `generic_category`：错误码在所有平台含义一致，适合做**跨平台判断**；
- `system_category`：错误码来自底层系统，适合在调用系统 API 后**原样上报**；
- Windows 上 `std::system_category()` 的错误码是 Win32 错误码（如
  `ERROR_FILE_NOT_FOUND` = 2），Unix 上通常是 `errno`。

比较错误时优先用 `std::errc`：

```cpp
if (ec == std::errc::permission_denied) { ... }   // 跨平台
```

### 2.3 与 Origin 错误码的关系

Origin 内部会把系统错误转换成自己的 `ErrorCode`（例如文件系统封装把
`std::error_code` / 异常转换成 `ERR_DATE_TIME_*` / `ERR_FILESYS_*`），对外统一用 `ErrorCode` 返回值
传递（数据返回接口另提供同名的值返回重载）。因此：

- 使用 Origin 的工具接口时，直接读取/比较返回的 `ErrorCode`，不需要自己处理
  `std::error_code`；
- 直接调用标准库 / 系统 API 时，仍按标准方式使用 `std::error_code`。

### 2.4 实现边界（读代码前必看）

- `system_category` 到 Origin 错误码的映射仍有限：Windows 覆盖常见 Win32 错误；
  POSIX 的 `system_category` 复用 `generic_category` 的 errno 映射，未命中时回退
  `ERR_COMM_SYSTEM_ERROR`。不要指望从 `ErrorCode` 反推出精确的 `errno`。
- **值返回重载不能表达错误原因**：`get_parent_path` 在非法 UTF-8 / 无法编码时返回空串，
  `get_filename` 等函数在非法 UTF-8 / 无法编码时返回空串，`is_absolute_path` 返回
  `false`；需要区分错误时用 `ErrorCode` 版。
- C ABI 入口已统一捕获异常：失败时返回
  `nullptr` / `false` / `OFF`，`void` 入口静默返回。C 侧不会收到异常，但也拿不到
  详细错误码，不能把“返回安全值”当成“成功”。
- 名称与文案统一由 `src/libs/common/src/error/error_message.cpp` 内的静态表提供：
  成功码符号名为 `"ERR_COMM_SUCCESS"`、文案为 `"Success"`；未登记的值分别返回
  `"ERR_UNKNOWN_CODE"` / `"Unknown error code"`；返回静态存储期字符串，不分配内存。
  错误文本只用于展示，**不要解析文本做逻辑判断**。

## 三、添加新错误码

1. 在所属模块段内追加 `ERR_*` 宏：`COMM` 取 `1`–`99` 的下一个未用值，其他模块取
   `base + 1` 起的下一个未用值（段首 `base` 保留，`10000`–`10002` 固定给兜底码）；
   不得修改已有数值、不得跨段尾；
2. 新增模块先在 `400`–`9999` 领取一个百档空段并更新本文档的号段表，再按第 1 条分配；
3. 在 `src/libs/common/src/error/error_message.cpp` 的 `kErrorCodeTable` 中追加表项
   `MAKE_ERROR_CODE_ENTRY(ERR_..., "文案")`；必须保持按错误码升序（各模块段在前、兜底项在最后），
   编译期 `static_assert` 会校验顺序和唯一性，符号名由 `#ERR_...` 自动生成；
4. 同步 `src/libs/common/tests/error_code_test.cpp` 的全量列表与 `kModuleRanges` 段表，
   确保所有错误码都能查到名称和文案；如有需要，同步更新本文档与 `CHANGELOG.md`。

## 四、最佳实践

- **对外统一用 `ErrorCode`**，避免把 `std::error_code` 泄漏到公共接口；
- **错误文本统一用 `get_error_message(ErrorCode)`** 获取，不按来源模块挑 `get_*_err_msg`；
- **日志/统计用 `get_error_code_name(ErrorCode)` 或 `origin::format_error_code(ErrorCode)`**，
  不要依赖可读文案做逻辑判断；
- **不关心错误原因时可用值返回重载**（失败返回空串 / `0` / `Unknown`）；
  需要区分错误原因时用 `ErrorCode` 版；
- **跨平台比较用 `std::errc`**，不要直接比较 Windows 的 Win32 错误码；
- 在异步/线程池场景下，错误码随返回值传递，不需要额外保存上下文。
