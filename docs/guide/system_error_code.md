# 错误码与错误类别

本文分两部分：

1. Origin 自己的错误码体系（Common 统一错误目录 + 按 category 分发的文本查询）；
2. C++ 标准库的 `std::error_category`（`generic_category` / `system_category`），
   以及它们与 Origin 错误码的对应关系。

## 一、Origin 错误码

### 1.1 位布局

`ErrorCode` 是 64 位无符号整数，按位拆成三段（其余位保留）：

| 字段 | 位 | 掩码 | 说明 |
|---|---|---|---|
| reserved | 63–48、31–16 | `ERR_RESERVED_MASK` | 保留位，必须为 0 |
| category | 47–32 | `ERR_CATEGORY_MASK` | 错误类别（模块/子域统一编号） |
| id | 15–0 | `ERR_ID_MASK` | 类别内具体错误编号 |

错误码不设严重级别：`ERR_COMM_SUCCESS`（`0`）表示成功，任何非 0 值都表示错误；
提示和致命错误分别由日志与异常表达，不进入错误码。

```cpp
typedef uint64_t ErrorCode;
typedef uint16_t ErrCategory;
typedef uint16_t ErrorId;

#define MAKE_ERROR(category, errId)                                        \
    ((ErrorCode)(((uint64_t)(category) << ERR_CATEGORY_SHIFT) |            \
                 ((uint64_t)(errId) << ERR_ID_SHIFT)))
```

### 1.2 错误类别 ID

| 宏 | 值 | 归属 |
|---|---|---|
| `COMMON_CATEGORY_ID` | 1 | Common 通用错误 |
| `DATE_TIME_CATEGORY_ID` | 2 | date_time |
| `FILESYS_CATEGORY_ID` | 3 | filesystem |
| `CONTAINER_CATEGORY_ID` | 4 | container |

### 1.3 公共错误目录

所有类别的错误码定义（类别 ID、`ErrorId` 枚举、构造宏、`ERR_*` 常量）统一登记在
`origin/common/error/error_codes.h`；各模块不再单独提供错误码头，直接包含公共错误目录即可。

| 构造宏 | 示例 |
|---|---|
| `MAKE_COMMON_ERROR(id)` | `ERR_COMM_PARAM_INVALID`、`ERR_COMM_MALLOC_FAILED`、`ERR_COMM_SUCCESS` |
| `MAKE_DATE_TIME_ERROR(id)` | `ERR_DATE_TIME_MONTH_INVALID`、`ERR_DATE_TIME_TIMEZONE_INVALID` |
| `MAKE_FILESYS_ERROR(id)` | `ERR_FILESYS_NOT_FOUND`、`ERR_FILESYS_PERMISSION_DENIED` |
| `MAKE_CONTAINER_ERROR(id)` | `ERR_CONTAINER_OVERFLOW` |

`ERR_COMM_SUCCESS` 的值为 `0`，所有非零值都表示某种错误。通用错误（参数为空、越界、
缓冲区溢出等）只在 Common 登记一份，各模块不复制。

### 1.4 错误信息

```cpp
#include <origin/common/error/error_message.h>

const char* text = get_error_message(errCode);   // 任意模块的错误码 → 可读文本
```

`get_error_message` 按错误码自身的 `category` 分发，跨模块返回（如 utils 接口返回
`ERR_COMM_*`）不需要调用方选择函数，统一使用这一入口。

### 1.5 utils 的错误返回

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

- `MAKE_ERROR` 会先把 `category/id` 各自截到 16 位再拼接，超宽值不会污染相邻字段；
  但截断仍会改变原值，新增类别/错误编号时应保持在 16 位范围内；保留位恒为 0。
- `system_category` 到 Origin 错误码的映射仍有限：Windows 覆盖常见 Win32 错误；
  POSIX 的 `system_category` 复用 `generic_category` 的 errno 映射，未命中时回退
  `ERR_COMM_SYSTEM_ERROR`。不要指望从 `ErrorCode` 反推出精确的 `errno`。
- **值返回重载不能表达错误原因**：`get_parent_path` 在非法 UTF-8 / 无法编码时返回空串，
  `get_filename` 等函数在非法 UTF-8 / 无法编码时返回空串，`is_absolute_path` 返回
  `false`；需要区分错误时用 `ErrorCode` 版。
- C ABI 入口已统一捕获异常：失败时返回
  `nullptr` / `false` / `OFF`，`void` 入口静默返回。C 侧不会收到异常，但也拿不到
  详细错误码，不能把“返回安全值”当成“成功”。
- 文案统一由 `get_error_message` 按 `category` 查 `src/libs/common/src/error/error_message.cpp` 中的静态表：
  成功码返回 `"success"`，保留位非 0、未知 category 或未知 id 返回 `"Unknown error code"`；
  返回静态存储期字符串，不分配内存。错误文本只用于展示，**不要解析文本做逻辑判断**。

## 三、添加新错误码

1. 在 `origin/common/error/error_codes.h` 里登记 `ErrorId` 枚举值和 `ERR_*` 构造宏（现有编号不得修改或复用）；
2. 用统一构造宏生成错误码：

```cpp
#define MAKE_MYMOD_ERROR(errId) \
    MAKE_ERROR(MYMOD_CATEGORY_ID, errId)

#define ERR_MYMOD_BAD_CONFIG MAKE_MYMOD_ERROR(MYMOD_ERR_ID_BAD_CONFIG)
```

3. 新类别 ID 选一个未占用的值（当前 1~4 已用，见 1.2）；
4. 在 `src/libs/common/src/error/error_message.cpp` 的对应类别文案表里补上文案，并同步
   `common/tests/error_code_test.cpp` 的全量列表（测试会检查缺文案）。

## 四、最佳实践

- **对外统一用 `ErrorCode`**，避免把 `std::error_code` 泄漏到公共接口；
- **错误文本统一用 `get_error_message(ErrorCode)`** 获取，不按来源模块挑 `get_*_err_msg`；
- **不关心错误原因时可用值返回重载**（失败返回空串 / `0` / `Unknown`）；
  需要区分错误原因时用 `ErrorCode` 版；
- **跨平台比较用 `std::errc`**，不要直接比较 Windows 的 Win32 错误码；
- **错误信息只用于展示**，逻辑判断用错误码本身；
- 在异步/线程池场景下，错误码随返回值传递，不需要额外保存上下文。
