# 文件系统工具（`origin::filesystem`）

`std::filesystem` 的薄封装层：对外只暴露 `std::string`（UTF-8），可失败接口统一
返回 `ErrorCode`，不向调用方抛异常。数据返回接口同时提供同名的值返回重载
（忽略错误码，失败返回默认值），见“值返回便捷重载”一节。

设计说明与完整约定见头文件 `origin/filesystem/filesystem.h` 顶部注释。

## 头文件与命名空间

| 内容 | 头文件 | 命名空间 |
|---|---|---|
| 类型（`FileInfo`、`EntryType` 等） | `origin/common/types/filesystem_types.h` | **全局命名空间** |
| 常量 | `origin/common/constants/filesystem_constants.h` | `origin::filesystem` |
| 文件/目录操作 | `origin/filesystem/filesystem.h` | `origin::filesystem` |
| 文件写入器 | `origin/filesystem/file_writer.h` | `origin::filesystem` |

## 路径编码与模块边界

- **对外只暴露 UTF-8**：公共头 `origin/filesystem/filesystem.h` 的路径参数与返回值都是
  `std::string` / `std::string_view`（UTF-8），不暴露 `std::filesystem::path`。
- **公共入口统一转换一次**：每个公共入口先做一次 `utf8_to_path`，再转发到内部
  `detail/*_impl` 的 `std::filesystem::path` 接口；返回路径时经 `path_to_utf8` 转回 UTF-8。
  转换失败返回 `ERR_FILESYS_PATH_UTF8_INVALID`（输入）或 `ERR_FILESYS_PATH_ENCODE_FAILED`
  （输出），且失败时不修改出参。`is_path_too_long` 只做长度预检、不构造 `fs::path`，是这一
  约定的例外。
- **内部分层**：`src/filesystem/detail/` 下的 `*_impl` 接口使用 `std::filesystem::path`，
  平台差异集中在 `detail/native/`；这些接口不进入公共头、不导出符号，仅供 utils 内部调用。
- **ABI 结论**：内部三层重构本身没有改动公共头声明、导出符号（`UTILS_API`）与 DLL 导出，
  也不涉及跨语言 ABI 变化；但 2.0.0（major）同时移除了 `FileWriter` 的
  `filename_stem()` / `filename()` / `directory()` / `extension()` 四个公共成员，
  依赖这些接口的下游需改用 `full_path()` 加路径辅助函数并重新编译。

## 类型（全局命名空间）

```cpp
enum class PathType { Nonexistent, File, Directory };

enum class EntryType {
    Nonexistent = 0, File, Directory, SymbolLink,
    CharacterDevice, BlockDevice, Fifo, Socket, Unknown, None
};

enum class Permission { None = 0, Read = 1 << 0, Write = 1 << 1,
                        Execute = 1 << 2, ReadWrite = Read | Write,
                        All = Read | Write | Execute };

enum class FileAttribute { None = 0, Hidden = 1 << 0, Readonly = 1 << 1, System = 1 << 2 };

using FileSize = size_t;

struct FileInfo {
    std::string path;      // 传入的路径（与 get_file_info 的 path 参数一致）
    FileSize size;         // 文件大小（字节）
    EntryType type;        // 条目类型
    TimestampMs modify_time;  // 最后修改时间戳（Unix 纪元基准，毫秒）
};
```

## 常量（`origin::filesystem`）

| 常量 | Windows | Unix |
|---|---|---|
| `kMaxPathStd` | 260 | 4096 |
| `kMaxPathLong` | 32767 | 65536 |
| `kMaxFilename` | 256 | 255 |
| `kPathSep` | `"\\"` | `"/"` |
| `kAltPathSep` | `"/"` | `""` |

## 接口

> 所有路径参数和返回的路径字符串统一为 UTF-8。`utf8_to_path`（UTF-8 → 原生路径）
> 失败返回 `ERR_FILESYS_PATH_UTF8_INVALID`；`path_to_utf8`（原生路径 → UTF-8）失败返回
> `ERR_FILESYS_PATH_ENCODE_FAILED`。各接口是否已接入这两个码，见对应接口说明。
> 路径类型查询失败（如权限不足）时返回映射后的原始错误码（如
> `ERR_FILESYS_PERMISSION_DENIED`），不再归为 `ERR_FILESYS_NOT_FILE` / `ERR_FILESYS_NOT_DIRECTORY`。

### 路径处理（纯词法，不访问磁盘）

| 接口 | 说明 |
|---|---|
| `get_entry_type(path, out)` | 查询条目类型；成功返回 `ERR_COMM_SUCCESS`，不存在时 `out` 为 `Nonexistent`，无法识别的类型为 `Unknown`；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`；查询失败返回原始错误码且 `out` 不变；符号链接返回链接本身 |
| `get_entry_type(path)` | 返回 `EntryType`；不存在返回 `Nonexistent`，转换失败或查询失败返回 `Unknown`；符号链接返回链接本身 |
| `get_entry_type_name(type)` | 枚举转字符串 |
| `get_current_working_directory(out)` | 当前工作目录；`path_to_utf8` 失败返回 `ERR_FILESYS_PATH_ENCODE_FAILED` |
| `join_paths(parts, out)` | 拼接路径；`parts` 可为 `std::vector<std::string>` 或花括号初始化列表（元素为 `const char*` / `std::string` / `std::string_view`）；空列表返回空串（成功），空片段忽略；片段不是合法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID` |
| `normalize_path(path, out)` | `lexically_normal`：折叠 `.`、`..`、重复分隔符 |
| `make_absolute_path(rel_path, base_dir, out)` | 空 `rel_path` 返回 `base_dir`（为空取 cwd）；绝对路径忽略 `base_dir`；Windows `\foo`、`C:foo` 按系统语义解析；其余按 `base_dir / rel_path` |
| `make_absolute_path(path, out)` | 等价于 `base_dir` 为空（使用 cwd）的三参数形式 |
| `absolute_path(rel_path, base_dir = "")` | 值返回版本；失败返回空串；`base_dir` 为空时使用 cwd |
| `get_parent_path(path, out)` | 父目录；`a/b/` → `a/b`；空路径返回空串（成功）；输入非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，输出无法编码返回 `ERR_FILESYS_PATH_ENCODE_FAILED` |
| `get_parent_path(path)` | 父目录；失败或空路径返回空串 |
| `get_filename(path, out)` | 文件名；`a/b/` → 空串；空路径返回空串（成功）；输入非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，输出无法编码返回 `ERR_FILESYS_PATH_ENCODE_FAILED` |
| `get_filename(path)` | 文件名；失败或空路径返回空串 |
| `get_stem(path, out)` | 去掉最后一段扩展名；`archive.tar.gz` → `archive.tar`，`.gitignore` → `.gitignore`；空路径或末尾分隔符返回空串（成功）；输入非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，输出无法编码返回 `ERR_FILESYS_PATH_ENCODE_FAILED` |
| `get_stem(path)` | 去掉最后一段扩展名；失败或空路径返回空串 |
| `get_extension(path, out)` | 含点的扩展名；`archive.tar.gz` → `.gz`，`.gitignore` → 空串；空路径或末尾分隔符返回空串（成功）；输入非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，输出无法编码返回 `ERR_FILESYS_PATH_ENCODE_FAILED` |
| `get_extension(path)` | 含点的扩展名；失败或空路径返回空串 |
| `is_absolute_path(path, out)` | 纯词法判断是否绝对路径；Windows 下 UNC、`\\?\` 扩展长度路径和 `\\.\` 设备路径按绝对路径处理；非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID` |
| `is_absolute_path(path)` | 是否绝对路径；Windows 特判同上；非法 UTF-8 返回 `false` |
| `is_path_too_long(path)` | 按平台原生单位预检：Windows 转 UTF-16 后比较码元数与 `kMaxPathLong`（非法 UTF-8 按过长处理），POSIX 比较 UTF-8 字节数与 `kMaxPathStd` |

### 文件操作

| 接口 | 说明 |
|---|---|
| `is_file(path, out)` | 路径是否为普通文件；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`；查询失败返回原始错误码且 `out` 不变；其余情况成功并以 `out` 表示结果 |
| `is_file(path)` | 路径是否为普通文件；失败返回 `false` |
| `create_file(path)` | 创建空文件；已存在且为普通文件时直接返回成功（**不截断**）；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID` |
| `delete_file(path)` | 删除文件；不存在视为成功；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID` |
| `copy_file(src, dest, overwrite = false)` | 复制文件；源文件必须存在且为普通文件；目标不存在或为普通文件；目标已存在且 `overwrite=false` 返回 `ERR_FILESYS_ALREADY_EXISTS`；源/目标非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID` |
| `rename_file(src, dest, overwrite = false)` | 移动/重命名；源文件必须存在且为普通文件；目标不存在或为普通文件；目标已存在且 `overwrite=false` 返回 `ERR_FILESYS_ALREADY_EXISTS`；源/目标非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID` |
| `read_text_file(path, out)` | 按文本模式读文本到 `out`；失败时不修改 `out`；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`；打开失败按 `errno` 映射；**读取流错误**返回 `ERR_FILESYS_IO_ERROR`（原因见下方约定） |
| `read_binary_file(path, out)` | 以二进制模式读文件到 `out`；失败时不修改 `out`；错误码同 `read_text_file` |
| `write_text_file(path, content, overwrite = false)` | 写文本；目标不存在时创建（不会创建父目录）；`overwrite=false` 为追加（**默认**），`true` 为覆盖；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，目标存在但不是普通文件返回 `ERR_FILESYS_NOT_FILE`；打开、写入或关闭失败按 `errno` 映射，取不到 `errno` 时回退 `ERR_FILESYS_IO_ERROR`；Windows 文本模式写 CRLF（`FileWriter` 则是 binary 写入，统一 LF） |
| `write_binary_file(path, content, overwrite = true)` | 写原始字节；目标不存在时创建（不会创建父目录）；`overwrite=true` 为覆盖（**默认**），`false` 为追加；始终二进制模式，不转换换行或控制字符；错误码同 `write_text_file` |
| `get_file_size(path, out)` | 出参为字节数；路径按 UTF-8 解释并统一经 `utf8_to_path` 转换；非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，路径不存在返回 `ERR_FILESYS_NOT_FOUND`，非普通文件返回 `ERR_FILESYS_NOT_FILE`，查询/读取失败返回映射后的原始错误码，大小超出 `FileSize` 范围返回 `ERR_FILESYS_IO_ERROR`；失败不修改 `out` |
| `get_file_modify_time(path, out)` | 出参为最后修改时间戳（毫秒，Unix 纪元基准）；路径按 UTF-8 解释并统一经 `utf8_to_path` 转换（Windows 用 `GetFileAttributesExW` 读 `ftLastWriteTime`，POSIX 用 `fs::last_write_time` 的 `error_code` 重载）；非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，文件不存在返回 `ERR_FILESYS_NOT_FOUND`，非普通文件返回 `ERR_FILESYS_NOT_FILE`，查询/读取失败返回映射后的原始错误码；失败不修改 `out` |
| `get_file_info(path, out)` | 出参为 `FileInfo`；路径按 UTF-8 解释并统一经 `utf8_to_path` 转换（大小与修改时间复用内部实现，一次调用只做一次路径转换）；非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，路径不存在返回 `ERR_FILESYS_NOT_FOUND`，非普通文件返回 `ERR_FILESYS_NOT_FILE`，查询/读取失败返回映射后的原始错误码；失败不修改 `out` |

#### 文件读写约定

四个读写入口（`read_text_file` / `read_binary_file` / `write_text_file` / `write_binary_file`）共享以下约定：

- **默认参数不同，且刻意保持不变**：`write_text_file` 默认追加（`overwrite = false`），`write_binary_file` 默认覆盖（`overwrite = true`）。这是既有对外行为，统一默认值会静默改变已有调用方的结果，因此只在此明确标注，不做修改；需要明确语义时请总是显式传入 `overwrite`。读接口没有该参数。
- **文本/二进制语义**：`read_text_file` / `write_text_file` 使用文本模式（Windows 下写入把 `\n` 转为 CRLF、读取把 CRLF 转为 `\n`）；`read_binary_file` / `write_binary_file` 始终使用二进制模式，不转换换行或控制字符；`FileWriter` 始终以 binary 模式写入，`write_line` 固定追加 LF。
- **错误码规则**：路径非法 UTF-8 → `ERR_FILESYS_PATH_UTF8_INVALID`；路径查询 / 文件类型校验失败 → 透传映射后的原始错误码（如 `ERR_FILESYS_NOT_FOUND`、`ERR_FILESYS_NOT_FILE`、`ERR_FILESYS_PERMISSION_DENIED`）；打开、写入、关闭失败 → 能取得 `errno` 时按 `errno` 映射，否则回退 `ERR_FILESYS_IO_ERROR`。
- **读循环失败的兜底**：`std::ifstream` 读取失败只置流状态，不保证产生 `errno`，无法进一步细分，因此读循环失败固定返回 `ERR_FILESYS_IO_ERROR`。这是设计决定，不是待修缺陷。
- 所有 `ErrorCode` 读接口在失败时不修改 `out`；写接口不会创建父目录。

### 目录操作

| 接口 | 说明 |
|---|---|
| `is_directory(path, out)` | 路径是否为目录；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`；查询失败返回原始错误码且 `out` 不变；其余情况成功并以 `out` 表示结果 |
| `is_directory(path)` | 路径是否为目录 |
| `create_directory(path, recursive = true)` | 创建目录；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID` |
| `delete_directory(path, recursive = true)` | 删除目录；路径非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID` |

### FileWriter

```cpp
class FileWriter {
public:
    explicit FileWriter(std::string_view file, bool overwrite = true);

    [[nodiscard]] ErrorCode reopen(bool overwrite = true);
    [[nodiscard]] ErrorCode close();
    [[nodiscard]] ErrorCode write(std::string_view str);
    [[nodiscard]] ErrorCode write_line(std::string_view str);
    [[nodiscard]] ErrorCode flush();

    [[nodiscard]] FileSize size() const;
    [[nodiscard]] std::string full_path() const;
};
```

适合高频写入场景（内部缓冲，减少系统调用）。

行为细节：

- 构造函数打开文件并自动创建父目录；失败抛异常：路径为空或不是合法 UTF-8 为 `std::invalid_argument`，创建父目录/打开失败为 `std::runtime_error`；
- 路径参数按 UTF-8 解释；构造时校验 UTF-8 并按当前工作目录规范化为绝对路径，再转换为本机路径后打开文件（Windows 下非 ASCII 路径经 UTF-8 → UTF-16 转换，不按 ACP 解析）；`reopen()` 沿用同一绝对路径，不受之后工作目录变化影响；
- `reopen()` 只重新打开文件，**不会**创建父目录；先 best-effort 关闭当前句柄，close 失败只记录并强制丢弃旧流，仍会尝试打开新文件，返回值由打开结果决定；旧文件 close 失败可能丢失最后一段数据；
- 构造/重开成功后会固定 `sleep_ms(10)` 等待文件系统就绪（Windows 上更明显）；
- `write` / `write_line` / `flush` / `close` 直接返回 `ErrorCode`，调用方应检查；不再提供隐藏状态的 `get_last_error()`；
- `write` / `write_line` 以 binary 模式写入，不做平台换行转换：`write_line` 固定追加 1 个 `\n`，Windows 下也是 LF；`size()` 按字节数记账，与磁盘实际大小一致，`flush()` 后仍会用实际文件大小校准；
- `flush()` 只刷新写缓冲，文件保持打开；失败时数据未落盘，但文件仍可用，可以重试；
- `close()` 只负责释放句柄，不显式 flush；需要判断缓冲是否落盘时先调用 `flush()` 并检查返回值，再调用 `close()`。`close()` 返回错误表示关闭过程不干净或数据可能未落盘，对象不应继续写入；需要继续写时用 `reopen()`；
- `close()` 可重复调用；关闭后 `size()` 回退到磁盘查询；
- `full_path()` 返回构造时规范化后的绝对路径；不再提供 `filename_stem()` / `filename()` /
  `directory()` / `extension()` 便捷接口，需要时用 `full_path()` 配合 `get_stem` /
  `get_filename` / `get_parent_path` / `get_extension` 拆分。

线程安全：

- 同一实例上的 `write` / `write_line` / `flush` / `reopen` / `close` / `size` 由内部互斥锁串行化，可多线程并发调用；`write_line` 的内容写入与换行追加、`reopen` 的关闭与重新打开都在单次持锁期间完成；调用顺序由锁和线程调度决定；
- `full_path()` 只读取构造后不再变化的绝对路径信息，不参与加锁；
- 锁只保护单个 `FileWriter` 实例；多个实例并发操作同一文件时的写入交错、截断等仍需调用方自行同步；对象销毁时也需由调用方保证没有其他线程正在访问该实例。

### 值返回便捷重载（忽略错误码）

不需要区分错误原因时，可以直接取返回值，失败时返回默认值：

| 接口 | 失败时 |
|---|---|
| `std::string get_current_working_directory()` | 空串 |
| `std::string join_paths(parts)` | 空串（空列表也返回空串）；`parts` 同样支持 `std::vector<std::string>` 与花括号初始化列表 |
| `std::string normalize_path(path)` | 空串 |
| `std::string absolute_path(rel_path, base_dir = "")` | 空串 |
| `std::string get_parent_path(path)` | 空串 |
| `std::string get_filename(path)` | 空串 |
| `std::string get_stem(path)` | 空串 |
| `std::string get_extension(path)` | 空串 |
| `std::string read_text_file(path)` | 空串 |
| `std::vector<uint8_t> read_binary_file(path)` | 空容器 |
| `FileSize get_file_size(path)` | `0` |
| `TimestampMs get_file_modify_time(path)` | `0` |
| `FileInfo get_file_info(path)` | 默认构造的 `FileInfo`（`path` 为空、`type` 为 `Nonexistent`、`size`/`modify_time` 为 `0`） |

> 注意：路径辅助函数的 ErrorCode 版本会返回错误码；值返回版本在非法 UTF-8 /
> 无法编码时返回空串或 `false`，无法区分具体错误原因，需要错误详情时用
> `ErrorCode` 版本。

## 错误处理

- 可失败接口统一返回 `ErrorCode`：成功为 `ERR_COMM_SUCCESS`，失败为具体错误码；
- 需要产出值的接口（`read_text_file`、`get_file_size`、`join_paths` 等）用出参返回，
  失败时出参不被修改；同名的值返回重载会直接返回结果，失败时返回默认值（见上表）；
- 底层 I/O 失败优先按 `errno` 映射为具体错误码；`std::fstream` 不保证产生 `errno` 时
  回退 `ERR_FILESYS_IO_ERROR`，文件读写的详细约定见「文件读写约定」；
- 错误文本用纯函数获取，不再依赖 thread-local：

```cpp
#include <origin/filesystem/filesystem.h>
#include <origin/common/error/error_codes.h>
#include <origin/common/error/error_message.h>

const ErrorCode rc = origin::filesystem::create_directory("logs/app");
if (rc != ERR_COMM_SUCCESS) {
    std::printf("create_directory failed: %s\n", get_error_message(rc));
}
```

## 示例

```cpp
#include <cstdio>

#include <origin/filesystem/filesystem.h>
#include <origin/common/error/error_codes.h>
#include <origin/common/error/error_message.h>

int main()
{
    std::string dir;
    if (origin::filesystem::make_absolute_path("logs", "", dir) != ERR_COMM_SUCCESS) {
        return 1;
    }
    if (const ErrorCode rc = origin::filesystem::create_directory(dir, true);
        rc != ERR_COMM_SUCCESS) {
        std::printf("create_directory failed: %s\n", get_error_message(rc));
        return 1;
    }

    std::string file;
    (void)origin::filesystem::join_paths({dir, "app.log"}, file);
    if (const ErrorCode rc = origin::filesystem::create_file(file); rc != ERR_COMM_SUCCESS) {
        std::printf("create_file failed: %s\n", get_error_message(rc));
        return 1;
    }
    if (const ErrorCode rc = origin::filesystem::write_text_file(file, "hello\n", true);
        rc != ERR_COMM_SUCCESS) {
        std::printf("write failed: %s\n", get_error_message(rc));
        return 1;
    }

    FileInfo info{};
    if (origin::filesystem::get_file_info(file, info) == ERR_COMM_SUCCESS) {
        std::printf("%s: %zu bytes, type=%d\n",
                    info.path.c_str(),
                    info.size,
                    static_cast<int>(info.type));
    }
    return 0;
}
```

## 注意事项

- 所有路径参数/返回值都是 UTF-8；Windows 内部转 UTF-16；
- 输入 `\` 和 `/` 都接受，返回值使用平台原生分隔符；
- `normalize_path`、`make_absolute_path` 都是纯词法操作，**不检查路径是否存在**，
  也不解析符号链接；
- `make_absolute_path` 对 Windows 的 `\foo`、`C:foo` 不与 `baseDir` 拼接，分别按
  当前盘根、该盘当前目录解析；`baseDir` 为相对路径时按 cwd 解析；
- `create_directory` / `delete_directory` 的 `recursive` 默认为 `true`；
- Windows 长路径（>260）需要系统启用长路径支持，`is_path_too_long` 只做预检。
