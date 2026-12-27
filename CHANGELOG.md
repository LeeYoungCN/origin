# 更新日志

本项目版本号遵循 [语义化版本](https://semver.org/lang/zh-CN/)。

版本号的唯一来源是 **`CMakeLists.txt` 里的 `ORIGIN_VERSION_FILE`**（解析逻辑在 `cmake/version/project_version.cmake`）：

- 发版 = 一个把 `ORIGIN_VERSION_FILE` 改成新版本号、同时在本文加一节的提交，然后打**同名** tag（`v1.2.3`）；
- CI 只做**校验**：tag 与 `ORIGIN_VERSION_FILE` 不一致时构建直接失败，不再往编译里注入版本号；
- 非发布构建（本地、分支）由 CMake 自动把 git 状态追加成 `1.2.3-dev+g<短 sha>`（工作区脏还会带 `-dirty`），
  所以本地编出来的库不会自称已发布版本；
- 需要临时覆盖版本时用 `-DORIGIN_VERSION=x.y.z`，只影响当前构建目录。

版本位与 ABI 的关系：

| 改动 | 版本位 | SOVERSION（major） |
|---|---|---|
| 仅新增接口 / 类成员 | minor | 不变，可直接替换库 |
| 修复 bug、改实现 | patch | 不变 |
| 删除接口、改签名、改虚函数布局 | major | 变化，依赖方需重编 |

## [2.0.0] - 未发布

### 新增

- `common`：调试日志支持运行时配置输出目标。新增 C++ 接口
  `origin::debug::DebugLogger::set_output(Output, utf8_path = {}, overwrite = false)` 与
  C 接口 `origin_debug_logger_set_output(OriginDebugOutput, utf8_path, overwrite)`，
  支持 `Stdout`（默认）、`Stderr`、`File`（UTF-8 路径，追加或覆盖）；所有目标统一以
  `FILE*` 写入，切换失败保持原输出不变，每条写入后立即 flush。**行为变更**：默认输出由
  原来的「INFO 及以下 stdout、WARN 及以上 stderr」按级别分流收敛为单一 stdout 流，
  与 `Logging` 的默认 `StdoutSink` 一致；级别过滤、日志格式与 `FATAL` abort 语义不变，
  不增加 C ABI 版本。
- 文档：新增 `docs/guide/log_format.md`，约定调试日志正文采用“事件句 + `key=value` 字段”，
  值按类型定界（字符串始终 `"..."`、数字/布尔裸写、数组 `[...]`、对象 `{...}`），
  容器内按 JSON 规则转义；同步文档索引与 Logging 指南入口。
- `common`：建立公共错误目录，所有类别的错误码定义集中到
  `origin/common/error/error_codes.h`，名称与文案集中到 Common 静态表，并新增统一查询接口
  `origin/common/error/error_message.h`：`get_error_message(ErrorCode)` 返回可读文案；
  新增 `get_error_code_name(ErrorCode)` 返回稳定符号名；新增 C++ `origin::format_error_code(ErrorCode)`
  输出固定格式 `code="...", message="..."`。跨模块返回（如 utils 接口返回 `ERR_COMM_*`）
  无需调用方挑选查询函数。按模块命名的旧文案函数 `get_comm_err_msg` / `get_utils_err_msg`
  及兼容头 `common_error_code.h` / `utils_error_code.h` 已删除，统一使用这些查询入口。
- `common`：新增公共头 `origin/common/format/kv.hpp`，提供 `origin::format_kv_field(key, value)`
  生成单个 KV 字段文本：算术类型（数字、布尔）裸写，字符串加双引号，供日志与文本输出复用。
- `logging`：新增 `create_task_pool()` 无参重载与 C ABI `origin_create_task_pool_default()`，
  默认容量 `TASK_POOL_DEFAULT_CAPACITY`（8192）、默认工作线程数
  `TASK_POOL_DEFAULT_THREAD_CNT`（1）。`TaskPool` 补上上限校验：容量上限
  `TASK_POOL_MAX_CAPACITY`（262144，按当前槽位约 37MB，受
  `TASK_POOL_MAX_QUEUE_MEMORY_BUDGET` 96MiB 约束）、线程数上限
  `TASK_POOL_MAX_THREAD_CNT`（64），越界抛 `std::out_of_range`，C ABI 返回 `NULL`；
  `capacity == 0` 的错误文本统一为 `Capacity must be greater than zero.`
  （此前实际由 `BlockingQueue` 抢先抛出，`TaskPool` 里的分支不可达）。
- `utils`：新增 `absolute_path(rel_path, base_dir = "")` 值返回接口，失败返回空串；
  需要错误原因时用 `make_absolute_path` 的 ErrorCode 重载。
- `utils`：新增 `write_binary_file(path, content, overwrite = true)`，以二进制模式写入原始字节；
  默认覆盖，`overwrite=false` 为追加；目标不存在时创建，不创建父目录。
- `utils`：新增 `ErrorCode get_filename(std::string_view, std::string&)` 重载，
  输入非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，文件名无法编码返回
  `ERR_FILESYS_PATH_ENCODE_FAILED`；值返回重载失败或空路径返回空串。
- `utils`：新增 `ErrorCode is_absolute_path(std::string_view, bool&)` 重载，
  输入非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`；值返回重载失败时返回 `false`。
  Windows 下 `is_absolute_path` 将 UNC、`\\?\` 扩展长度路径和 `\\.\` 设备路径
  视为绝对路径。
- `utils`：新增 `ErrorCode is_file(std::string_view, bool&)` 重载，
  输入非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`；值返回重载失败时返回 `false`。
- `utils`：`join_paths` 新增 `std::initializer_list<std::string_view>` 重载（ErrorCode 与值返回
  各一个），花括号调用支持 `const char*` / `std::string` / `std::string_view` 混用，不再构造
  临时 `std::string` / `std::vector`；原有 `std::vector<std::string>` 重载保留，语义一致。

### 变更

- **BREAKING** `common`：错误码模型简化为“模块号段 + 段内连续”——`ErrorCode` 仍为 64 位无符号整数，
  `ERR_COMM_SUCCESS`（`0`）是唯一成功值，也是唯一从 `0` 开始的编号；每个模块预留 100 个编号
  （段首 `base` 保留），除成功码外错误码从所属段 `base + 1` 开始连续追加：
  `COMM` `0`–`99`、`DATE_TIME` `100`–`199`、`FILESYS` `200`–`299`、`CONTAINER` `300`–`399`，
  新模块从 `400` 起按百档顺序领取空段。三个兜底错误码 `ERR_COMM_SYSTEM_ERROR` /
  `ERR_COMM_GENERIC_ERROR` / `ERR_COMM_UNKNOWN_ERROR` 固定占用 `10000` 起的预留段，位于全表末尾，
  新增模块错误码不影响其数值。
  删除 `ErrCategory`、`ErrorId`、`ERR_CATEGORY_MASK/SHIFT`、`ERR_ID_MASK/SHIFT`、
  `ERR_RESERVED_MASK`、`MAKE_ERROR`、各 `*_CATEGORY_ID`、`*_ERR_ID_*` 枚举以及
  `MAKE_COMMON_ERROR` / `MAKE_DATE_TIME_ERROR` / `MAKE_FILESYS_ERROR` / `MAKE_CONTAINER_ERROR`
  构造宏；`ERR_*` 直接使用最终数值。删除 `origin/container/container_error_code.h` 与
  `get_container_err_msg`，container 错误码改从 `origin/common/error/error_codes.h` 获取。
  错误码宏按模块保留前缀：`ERR_COMM_*`、`ERR_DATE_TIME_*`、`ERR_FILESYS_*`、`ERR_CONTAINER_*`。
  成功码文案由 `"success"` 统一为 `"Success"`，`ERR_COMM_MALLOC_FAILED` 文案由
  `"malloc failed"` 统一为 `"Malloc failed"`。
- **BREAKING** `common`：`origin::type_traits` 的命名统一为 `PascalCase` / `kPascalCase`：
  `remove_cvref_t` → `RemoveCvRefT`，`is_direct_string_type` / `is_numeric_type` /
  `is_convertible_to_string` → `IsDirectStringType` / `IsNumericType` / `IsConvertibleToString`，
  对应变量模板 `is_direct_string_type_v` / `is_numeric_type_v` / `is_convertible_to_string_v`
  → `kIsDirectStringTypeV` / `kIsNumericTypeV` / `kIsConvertibleToStringV`。
- **BREAKING** `container`：`BlockingQueue` 的类型别名 `allocator_type` / `traits_type` 改为
  `AllocatorType` / `TraitsType`。
- **BREAKING** `utils`：`FileWriter` 改为构造即打开，失败抛异常；删除 `open()`，首次打开使用构造函数，
  `reopen()` 保留用于运行期重开；`BasicFileSinkImpl` 直接构造 `FileWriter(file, overwrite)`，
  不再先构造再调用 `open()`。
- **BREAKING** `utils`：`FileWriter` 改为 binary 模式写入，`write_line` 固定追加 `\n`，
  Windows 下不再把 `\n` 转成 `\r\n`；`size()` 按实际字节数记账。`write_text_file` 未改，
  仍按文本模式在 Windows 写 CRLF。
- **BREAKING** `utils`：`FileWriter` 移除 `filename_stem()` / `filename()` / `directory()` /
  `extension()` 四个只读便捷接口；需要路径信息时使用 `full_path()`，再按需用 `get_stem()` /
  `get_filename()` / `get_parent_path()` / `get_extension()` 拆分。
- `utils`：`write_text_file` 目标文件不存在时创建文件，不再返回 `ERR_FILESYS_NOT_FOUND`；
  不会创建父目录，目标存在但不是普通文件时返回 `ERR_FILESYS_NOT_FILE`。
- `utils`：`read_text_file` / `read_binary_file` 共用分块读取与流状态检查；读取流错误返回
  `ERR_FILESYS_IO_ERROR` 且不修改出参；打开失败且 `errno` 为 0 时也返回 `ERR_FILESYS_IO_ERROR`，
  不再返回成功。
- `utils`：`FileWriter` 内部 `size()` / `get_file_size_it()` 补 `const`；`reopen()` / `close()`
  保持非 const（二者会修改文件状态）。`kLfLength` 保留原语义，仍表示平台文本模式换行长度。
- **BREAKING** `utils`：`get_directory()` 重命名为 `get_parent_path()`，并新增
  `ErrorCode get_parent_path(std::string_view, std::string&)` 重载；输入非法 UTF-8
  返回 `ERR_FILESYS_PATH_UTF8_INVALID`，父目录无法编码返回
  `ERR_FILESYS_PATH_ENCODE_FAILED`，值返回重载失败或空路径返回空串。
- **BREAKING** `utils`：`file_exists()` / `dir_exists()` 重命名为 `is_file()` / `is_directory()`，
  分别判断路径是否为普通文件、是否为目录，语义不变。
- **BREAKING** `utils`：`create_dir()` / `delete_dir()` 重命名为
  `create_directory()` / `delete_directory()`，语义不变。
- **BREAKING** `utils`：`get_current_working_dir()` 重命名为
  `get_current_working_directory()`，语义不变。
- `utils`：`is_directory` / `create_directory` / `delete_directory` 输入空路径返回
  `ERR_COMM_PARAM_EMPTY`。
- `utils`：新增 `ErrorCode is_directory(std::string_view, bool&)` 重载；路径非法 UTF-8
  返回 `ERR_FILESYS_PATH_UTF8_INVALID`。
- `utils`：`create_file` / `delete_file` 校验输入路径 UTF-8，非法路径返回
  `ERR_FILESYS_PATH_UTF8_INVALID`。
- **BREAKING** `utils`：`get_filename_stem()` 重命名为 `get_stem()`，并新增
  `ErrorCode get_stem(std::string_view, std::string&)` 重载；输入非法 UTF-8
  返回 `ERR_FILESYS_PATH_UTF8_INVALID`，stem 无法编码返回
  `ERR_FILESYS_PATH_ENCODE_FAILED`，值返回重载失败或空路径返回空串。
- `utils`：新增 `ErrorCode get_extension(std::string_view, std::string&)` 重载；
  输入非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，扩展名无法编码返回
  `ERR_FILESYS_PATH_ENCODE_FAILED`，值返回重载失败或空路径返回空串。
- **BREAKING** `utils`：移除 `process::get_proc_filename_stem()` 的 ErrorCode 与值返回重载；
  需要进程名时用 `get_stem(get_executable_path())` 组合。
- **BREAKING** `logging`：`LogLevel` 枚举值统一改为 PascalCase
  （`Trace`/`Debug`/`Info`/`Warn`/`Error`/`Fatal`/`Off`），避免与 Windows SDK 的
  `ERROR` 等宏冲突；C ABI 的 `LOG_LEVEL_C_*` 和日志文本 `TRACE`/`ERROR` 等不变。
- **BREAKING** `logging`：移除默认日志文件机制，删除 `BasicFileSink` / `DailyFileSink` /
  `RotatingFileSink` 的无参构造函数以及内部 `get_default_log_file`；文件 sink 必须显式传入
  `file`，不再隐式共享 `<可执行文件目录>/logs/<可执行文件名>.log`。
- **BREAKING** `logging`：公共头与 `LogMsg` 按编码规范改名：`LogMsg` 字段
  `loggerName` / `threadId` / `procId` 改为 `logger_name` / `thread_id` / `proc_id`，
  `create_log_msg` / `init_log_msg` 的 `loggerName` 参数改为 `logger_name`；
  `PatternFormatter::DEFAULT_PATTERN` 改为 `kDefaultPattern`；
  `DailyFileSink::DEFAULT_ROTATION_HOUR` / `DEFAULT_ROTATION_MINUTE` /
  `DEFAULT_MAX_FILES` / `MAX_FILES` 改为 `kDefaultRotationHour` /
  `kDefaultRotationMinute` / `kDefaultMaxFiles` / `kMaxFiles`；
  `RotatingFileSink::DEFAULT_MAX_FILE_SIZE` / `DEFAULT_MAX_FILES` / `MAX_FILES` /
  `MIN_INDEX` / `MAX_INDEX` 改为 `kDefaultMaxFileSize` / `kDefaultMaxFiles` /
  `kMaxFiles` / `kMinIndex` / `kMaxIndex`。C ABI 不受影响。
- **BREAKING** `container`：公共常量按编码规范改名：
  `BLOCKING_QUEUE_DEFAULT_CAPACITY` 改为 `kBlockingQueueDefaultCapacity`，
  `CONCURRENT_BLOCKING_QUEUE_DEFAULT_TIMEOUT` / `CONCURRENT_BLOCKING_QUEUE_DEFAULT_CAPACITY`
  改为 `kConcurrentBlockingQueueDefaultTimeout` / `kConcurrentBlockingQueueDefaultCapacity`；
  头文件参数名、私有成员与宏参数同步对齐（`duration_ms`、`queue_mtx_`、`err_id` 等），
  `CTN_ERR_ID_OVERFLOW` 注释修正为“溢出”。C ABI 与错误码不变。
- **BREAKING** `common`：按编码规范统一公共类型与常量命名：`EntryType` 枚举值改为
  PascalCase（`Nonexistent` / `File` / `Directory` / `SymbolLink` / `CharacterDevice` /
  `BlockDevice` / `Fifo` / `Socket` / `Unknown`），`FileInfo::modifyTime` 改为
  `modify_time`；`TimeZone` 由 C 风格枚举改为 `enum class TimeZone { Utc, Local }`，
  `GetTimeZoneString` 改为 `get_time_zone_string`；`date_time_constants.h` /
  `filesystem_constants.h` 中的编译期常量改为 `kPascalCase`（如 `DEFAULT_TIME_FMT` →
  `kDefaultTimeFmt`、`MAX_PATH_STD` → `kMaxPathStd`、`PATH_SEP` → `kPathSep` 等）。
  枚举显示名、错误码与 C ABI 不受影响。
- **BREAKING** `utils`：公共头参数名按编码规范改为 `snake_case`：`date_time.h` 的
  `timeZone` / `dateTime` / `timeString` / `bufferSize` / `outLen` 改为
  `time_zone` / `date_time` / `time_string` / `buffer_size` / `out_len`；
  `utils_error_code.h` 的 `get_utils_err_msg` 参数 `errCode` 改为 `err_code`，
  `MAKE_DATE_TIME_ERROR` / `MAKE_FILESYS_ERROR` 宏参数 `errId` 改为 `err_id`；
  `FileWriter` 私有成员 `_pimpl` 改为 `p_impl_`。行为与 ABI 不变。
- **BREAKING** `common`：调试日志拆分为 C/C++ 两套接口。C 接口移至
  `origin/common/debug/debug_logger_c.h`（`OriginDebugLevel`、`ORIGIN_DEBUG_LEVEL_*`、
  `origin_*` 函数与 `ORIGIN_DEBUG_C_*` 宏）；C++ 接口保留在 `debug_logger.hpp` 并迁入
  `origin::debug` 命名空间（`Level` 与 `DebugLogger` 单例类：`get_level` / `set_level` /
  `should_log` / `log`）。`ORIGIN_DEBUG_ERR` 改名为 `ORIGIN_DEBUG_ERROR`，通用日志宏
  `ORIGIN_DEBUG_LOGGER` 改名为 `ORIGIN_DEBUG_LOGGER_LOG`，新增 `ORIGIN_DEBUG_LOGGER()` 获取单例；
  其余 `ORIGIN_DEBUG_*` 宏名不变；宏统一使用 `__func__` 且不再依赖 `__VA_OPT__`；删除无引用的
  `assert.h`（`ORIGIN_ASSERT` / `COMMON_ASSERT_MSG`）。C ABI 不变。

- 三方仓引用方式改为 ThirdPartyBuild 的接入脚本：`CMakeLists.txt` 保留
  `if (NOT CMAKE_THIRD_PARTY_PATH)` 兜底（默认 `<源码>/third_party`），随后
  `include("${CMAKE_THIRD_PARTY_PATH}/cmake/ThirdPartyBuildConfig.cmake")`；脚本按消费方
  编译器与构建类型自动挑预设，把选中预设的 `googletest` / `cjson` 加进 `CMAKE_PREFIX_PATH`，
  再把 `CMAKE_THIRD_PARTY_PATH` 回填成 `<root>/<preset>`，下游路径变量与
  `configure_summary` / `origin_build.conf` 输出不变。
  `CMAKE_THIRD_PARTY_PATH` 的语义从"某个预设目录"变成"放多个预设的根目录"（preset 里填
  `${sourceDir}/third_party`；指向某个预设目录或解压包根目录也仍然可用）。
  需要钉死预设时用 `THIRD_PARTY_BUILD_PRESET`。`src/CMakeLists.txt` 改为标准
  `find_package(GTest CONFIG QUIET)`，判 `TARGET GTest::gtest` 决定是否回退 `FetchContent`。
  不再拼 `third_party/${CMAKE_PRESET}`。

- 预编译三方仓不再进版本库（ThirdPartyBuild 从 v1.2.0 起把 `release/` 移出 git）：
  CI 的 `third_party` 改为从 ThirdPartyBuild 的 GitHub Release 下载对应预设的包并解压到
  `third_party/<preset>/`；本地仍用目录联接指向其 `release/`。

- 修复 MSVC + ASan 下测试链接失败（`LNK2038`/`LNK1319`，`annotate_string` /
  `annotate_vector` / `annotate_optional`）：MSVC STL 会按是否带 `/fsanitize=address`
  给容器 ASan 注解打 `detect_mismatch` 标记，预编译 `googletest` 与 ASan 测试对象标记不一致。
  `ORIGIN_ENABLE_ASAN=ON` 且编译器为 MSVC 时改为源码构建 `googletest` 并补同样的 ASan 选项；
  同时去掉传给 `link.exe` 的无效 `/fsanitize=address`（消除 `LNK4044`）。

- 错误处理统一为长期方案：可失败接口返回 `ErrorCode`，错误文本用
  `get_utils_err_msg(code)` / `get_comm_err_msg(code)`；公共 thread-local API
  （`get_thread_last_err*`）及其内部实现已彻底移除，错误只随返回值传递。
- `date_time` 的可失败接口改为 `ErrorCode` + 出参：`local_date_time`、
  `utc_date_time`、`timestamp_to_date_time`、`date_time_to_timestamp`、
  `format_time_string`、`append_time_string`、`format_time_buffer`；兼容重载已删除。
  格式化接口保留两套用法：值返回版（直接返回 `std::string` / `size_t`，`format` 与
  `timeZone` 有默认值，失败返回空串/0）与 ErrorCode 版（所有参数显式传入）。
  值返回版声明在头文件，定义在 `.cpp`，不在头文件内联。
- **BREAKING**：`date_time` 的 `get_month_*` / `get_weekday_*` 移除 ErrorCode 出参版本，直接返回
  `std::string_view`，参数越界返回空视图；`thread` 的 `set_curr_thread_name` 改为 `void`，
  `get_curr_thread_name` 直接返回 `std::string`。这些接口没有可恢复的运行时失败，不再用
  `ErrorCode` 表达“参数越界/未设置”。
- `filesystem` 的读/路径接口改为 `ErrorCode` + 出参：`read_text_file`、
  `get_file_size`、`get_entry_type`、`get_current_working_directory`、`join_paths`、
  `normalize_path`、`make_absolute_path`；兼容重载已删除。
- 新增路径编码错误码：`ERR_FILESYS_PATH_UTF8_INVALID`（输入路径不是合法 UTF-8）、
  `ERR_FILESYS_PATH_ENCODE_FAILED`（原生路径无法编码为 UTF-8）；`get_current_working_directory`
  在 `path_to_utf8` 失败时返回后者。
- `join_paths` 空列表不再返回 `ERR_FILESYS_PATH_INVALID`，改为成功并返回空串；空片段会被忽略；
  拼接过程改为先转 `fs::path`，失败返回 `ERR_FILESYS_PATH_UTF8_INVALID` / `ERR_FILESYS_PATH_ENCODE_FAILED`。
- **BREAKING** `to_absolute_path` 更名为 `make_absolute_path`，并删除值返回重载：空 `relPath`
  返回 `baseDir`（为空取 cwd），不再返回空串；绝对路径忽略 `baseDir`；Windows 的 `\foo`、
  `C:foo` 不再与 `baseDir` 拼接，分别按当前盘根、该盘当前目录解析；`fs::absolute` 改用
  error_code 重载，失败不再抛异常，非法 UTF-8 日志也不再打印原始路径内容。保留省略
  `baseDir` 的二参 ErrorCode 重载（等价于以 cwd 为基准）。Windows 下 UNC 路径
  （`\\server\share` 或 `//server/share`）原样返回，避免 MSVC 与 MinGW 对 UNC 的
  解析差异导致结果被拼到当前盘根目录。
- `process` / `strings` 的可失败接口改为 `ErrorCode` + 出参：`get_proc_*`、
  `va_list_to_string`。
- `date_time` / `filesystem` / `process` / `strings` 的数据返回接口补充
  值返回便捷重载：直接返回结果，失败时返回空串 / `0` / `Unknown`，不需要写
  `ErrorCode` + 出参；需要区分错误原因时仍用原接口。`thread` 名称接口已直接返回值。
  `date_time` 的值返回重载定义已从头文件移到 `.cpp`，头文件只保留声明。
- `logging` 内部继续使用 utils 的值返回便捷接口（`format_time_string`、`join_paths`
  等），不引入 `ErrorCode` 出参；文件重试失败的日志只记录文件路径。
- **BREAKING**：`filesystem` 的写操作（`create_file` / `delete_file` / `copy_file` /
  `rename_file` / `write_text_file` / `create_dir` / `delete_dir`）返回值由 `bool`
  改为 `ErrorCode`（成功为 `ERR_COMM_SUCCESS`）。
- **BREAKING** `filesystem`：`get_entry_type_str(EntryType)` 由
  `origin::filesystem::get_entry_type_name(EntryType)` 取代，返回静态存储的
  `std::string_view` 显示名；声明移到 `origin/common/types/filesystem_types.h`，
  原 `UTILS_API` 符号删除，下游需重新编译并更新调用。
- **BREAKING**：`origin/utils/{filesystem_utils,date_time_utils,thread_utils,process_utils,
  string_utils}.h` 迁移为 `origin/<domain>/<domain>.h`（如 `origin/filesystem/filesystem.h`），
  `file_writer.h` 移到 `origin/filesystem/file_writer.h`；旧路径直接删除，下游需更新 include。
  命名空间（`origin::filesystem` 等）保持不变。
- **BREAKING**：`OriginConfigVersion.cmake` 的兼容策略由 `SameMajorVersion` 改为
  `SameMinorVersion`，1.0 的下游不会误匹配到 1.1（1.1 起头文件路径不兼容）。
- **BREAKING**：`origin::string` 命名空间改为 `origin::strings`，头文件
  `origin/string/string.h` 改为 `origin/strings/strings.h`，源文件改为 `strings.cpp`
  （复数形式表示工具集合，与 abseil 的 `absl::strings` 一致）。
- 文档整理：`docs/guide/` 下文件名统一为小写下划线（`date_time.md`、`filesystem.md`、
  `system_error_code.md`、`windows_sandbox_label.md`），并刷新过期的命名空间、
  头文件路径与示例。
- 删除人工维护的 `docs/status.md`（快照信息与 `README.md`、`docs/testing.md` 重复且已过时），
  文档索引与入口同步移除引用。
- 删除 `docs/audit/` 审计记录目录与 `origin-audit-fix` skill：全部审计项已关闭，
  待办与遗留问题统一由 GitHub Issues 跟踪；同步清理 `AGENTS.md` 与各文档中的审计流程和引用。
- 构建选项统一为 `ORIGIN_BUILD_TESTS` / `ORIGIN_ENABLE_ASAN`（原 `BUILD_TESTS` /
  `ENABLE_ASAN` 已移除），presets 与 `cmake_tools.sh` 同步更新。
- 编译选项按语言/目标收敛：删除与默认值重复的 `/MDd`、`/MD`、`-O3`、`-g3 -O0` 追加；
  `/permissive-`、`/Zc:__cplusplus`、`/Zc:preprocessor` 仅对 C++ 生效并排除 clang-cl；
  摘掉 MSVC 默认 flags 里的 `/W3`，避免 D9025（overriding `/W3` with `/W4`）。
- 警告按编译器选择且只作用于 Origin 的库目标：MSVC 使用 `/W4`，
  clang / clang-cl / GCC 使用 `-Wall -Wextra -Wconversion -pedantic`。
- 删除自定义 `DEBUG_MODE` / `NDEBUG_MODE` 宏；`ENABLE_TEST` 改名为
  `ORIGIN_ENABLE_TEST`，并在 `debug_logger.hpp` 派生 `ORIGIN_DEBUG_LOG_ENABLED`
  统一控制调试日志开关（Release 默认关闭，测试构建保持开启）。
- ASan 下同时清理 C flags 里的 `/RTC`；去掉置空 `CMAKE_THIRD_PARTY_PATH`。
- `CMakePresets.json` 与 `cmake_tools.sh` 对齐：显式写出 `CMAKE_INSTALL_PREFIX` /
  `CPACK_PACKAGE_DIRECTORY` / `ORIGIN_ENABLE_ASAN` / `ENV_PARAM_FILE`；`msvc_x86_*` 取消 hidden
  并注明需要 32 位工具链环境；补全 `preset_array` 里的 `win_clang_mingw_*` / `win_clang_cl_*`。
- 所有 C++ target 设置 `CXX_STANDARD 20` + `CXX_EXTENSIONS OFF`：编译器默认已满足 C++20
  时 CMake 不再输出 `-std`，导致 `compile_commands.json` 缺标准、clangd / clang-tidy 按
  C++17 解析（MinGW g++ 16 即如此）；改为显式输出 `-std=c++20` 并关闭 GNU 扩展（#23）。

- **BREAKING**：移除 `origin/common/debug/working_env.h` 及 C ABI `origin_show_working_env`。
  它是调试辅助接口，不参与库契约；对应 COMMON-001～003 的越界写/异常边界问题随删除消失。
- **BREAKING**：移除 `origin/container/cstring.hpp`（`CString`）。Container 层只保留阻塞队列，
  对应 CONTAINER-003/004/010 随删除消失；`ERR_CONTAINER_OVERFLOW` 错误码保留。
- **BREAKING**：移除 `origin::logging::root_logger_raw()`。公共路径统一使用
  `root_logger()` 返回的 `shared_ptr`，避免解锁后的裸指针 UAF（LOGGING-003）。
- **BREAKING**：`Logger::force_log` 改为受保护的 `Logger::log_unchecked`，仅作为 checked
  `log` 的末端实现，公共入口只保留按级别过滤的 `log`。同时删除 `log` / `trace` / `debug` /
  `info` / `warn` / `error` / `fatal` 的单值 `const T&` 重载：字符串统一用
  `std::string_view`，需要格式化时用 `std::format_string`（`info(42)` 需改写为
  `info("{}", 42)`）。
- **BREAKING**：`FileWriter` 构造即打开并删除公共 `open()`；路径非法、创建目录或打开失败
  分别抛 `std::invalid_argument` / `std::runtime_error`；`write` / `write_line` / `flush` /
  `close` 返回 `[[nodiscard]] ErrorCode`，删除 `get_last_error()`（UTILS-010/011）。
  `close()` 只释放句柄，不显式 flush；需要判断缓冲是否落盘时先调用 `flush()`。

- `script/cmake_tools.sh`：Windows 上不带 `-s` 时的默认 preset 由 `msvc_x64_debug` 改为
  `win_clang_cl_debug`；`--help` 的 preset 列表同步为全部 12 个 Windows preset，补上此前漏列的
  `win_clang_mingw_*` / `win_clang_cl_*`。
- 删除不再使用的 `script/check_clang.sh`（clang 构建/测试改用 `cmake_tools.sh` + 对应 preset）
  与 `script/refresh_def_str.sh`。
- MSVC 顶层构建启用 CMP0091，并默认 `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>DLL`，
  与预编译 googletest 的 `/MDd` 保持一致，避免干净配置出现 `LNK2038`。
- 版本/C ABI 测试从 `src/tests/test_version.cpp` 移到 `src/libs/common/tests/`，新增 `common_test`；
  聚合 `origin_test` 仍是全量入口，本地完整验证优先只跑它。
- 测试目标与进程统一改用 `_test` 后缀：`test_Common` → `common_test`、`test_Container` → `container_test`、
  `test_Utils` → `utils_test`、`test_Logging` → `logging_test`、`test_origin` → `origin_test`；
  OBJECT 目标同步改为 `<module>_test_obj`，`cmake_tools.sh --gtest-target` 默认值改为 `origin_test`。
- 动态库产物名统一改为全小写 snake_case：`OriginCommon` → `origin_common`、`OriginUtils` → `origin_utils`、
  `OriginLogging` → `origin_logging`（Debug 仍带 `d` 后缀，如 `origin_commond.dll`、`liborigin_common.so.2`）；
  下游 `find_package(Origin)` 包名不变。
- Windows 下不再覆盖 MinGW 默认的 `lib` 前缀：MSVC 产出 `origin_commond.dll` / `origin_commond.lib`，
  MinGW 产出 `liborigin_commond.dll` / `liborigin_commond.dll.a`；版本资源 `OriginalFilename` 与实际文件名
  同步，按名称加载 C ABI 的 MinGW 宿主需适配 `lib` 前缀。
- CMake 本地 target 与导出 target 名统一改为全小写：`Common` → `common`、`Container` → `container`、
  `Utils` → `utils`、`Logging` → `logging`，导出名相应变为 `Origin::common` / `Origin::container` /
  `Origin::utils` / `Origin::logging`；旧名直接移除，不保留兼容 alias，下游需同步更新链接名。
- MSVC C++ 目标补 `/EHsc`；缺少异常展开语义会让 `std::lock_guard` 析构不执行，异常路径残留互斥锁。
- `utils`：`filesystem` 内部按三层重组：公共入口（`filesystem/*.cpp`）统一做一次 UTF-8 与原生路径
  转换后转发到 `detail/*_impl`（`std::filesystem::path`），平台差异集中到 `detail/native/`；
  读写实现拆分为 `file_io.cpp` / `detail/file_io_impl.*`，调试日志统一为三段式结构。
  公共头 `origin/filesystem/filesystem.h` 的声明、导出符号与 ABI 均无变化。
- 删除遗留脚本 `script/deploy_origin.sh`：其 configure / build / install 流程已由统一入口
  `script/cmake_tools.sh`（`--configure --build --install`）覆盖，且存在 `--preset=all` 无效、
  每次配置清空构建目录等问题；日常构建与安装请使用 `cmake_tools.sh`。

### 修复

- `utils`：`detail::get_entry_type` 新增返回 `ErrorCode` 的内部重载作为主实现，并新增公共
  接口 `get_entry_type(std::string_view, EntryType&)` 对外暴露该错误码（查询失败返回映射后的
  原始错误码，如权限不足 `ERR_FILESYS_PERMISSION_DENIED`，且 `out` 不变），不再一律返回
  `EntryType::Unknown`；文件读写校验、`FileWriter` 构造、目录接口及 `is_file` /
  `is_directory` 的 ErrorCode 重载改为透传该错误，不再误报为 `ERR_FILESYS_NOT_FILE` /
  `ERR_FILESYS_NOT_DIRECTORY`（#3）。
- `utils`：`get_file_modify_time` 统一通过 `utf8_to_path` 转换路径：Windows 改用
  `fs::path` 的原生宽字符串调用 `GetFileAttributesExW`，不再重复做 UTF-8 → UTF-16 转换；
  POSIX 改用 `fs::last_write_time` 的 `std::error_code` 重载并去除 try/catch。
  非法 UTF-8 统一返回 `ERR_FILESYS_PATH_UTF8_INVALID`（原 Windows 分支为
  `ERR_FILESYS_PATH_INVALID`），前置文件类型校验失败透传原始错误码（#6 部分）。
- `utils`：`get_file_info` 统一通过 `utf8_to_path` 转换路径，复用内部
  `get_file_size_impl` / `get_file_modify_time_impl`，一次调用不再重复做路径转换；
  非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`，路径不存在返回 `ERR_FILESYS_NOT_FOUND`，
  非普通文件返回 `ERR_FILESYS_NOT_FILE`，失败不修改 `out`（#6 部分）。
- `utils`：`FileWriter` 通过 `utf8_to_path` 将规范化后的绝对路径转换为本机 `std::filesystem::path` 再打开文件，修复 Windows 下非 ASCII 路径打开失败的问题。
- 修复 `to_error_code` 使用 `std::throw_with_nested` 导致静态类型切片、
  `filesystem_error` / `system_error` 的具体错误码永远丢失的问题；未知 `error_category`
  不再在 Debug 下 `abort`；POSIX `system_category` 复用 errno 映射；异常携带空
  `error_code` 时不再返回成功。
- 支持被 `FetchContent` / `add_subdirectory` 嵌入：路径改用 `PROJECT_SOURCE_DIR`，
  `CMAKE_INSTALL_PREFIX` / `CMAKE_THIRD_PARTY_PATH` / `CPACK_PACKAGE_DIRECTORY` / `include(CPack)`
  只在顶层生效，测试与 ASan 选项统一使用 `ORIGIN_` 前缀，
  不再覆盖父项目的全局设置。
- 修复安装出来的 `OriginConfig.cmake` 缺少 `find_dependency(Threads)`，
  下游 `find_package(Origin)` 时报 `Threads::Threads` 目标找不到。
- `/W4` 暴露的死代码：`GetCppStandard` / `GetCStandard` 改为 `#elif` 链并补全返回值；
  `logging.cpp` 删除 `throw` 之后不可达的 `return`（9 处）；
  `filesystem_utils_path.cpp` 删除命名空间自引用 `using`。
- `cmake_tools.sh --preset=list` 输出为空、`--clean` 不带 `-s` 时会删到 `out/build` 根目录。
- CI：Windows runner 的 clang-cl 任务显式安装 LLVM 22（VS 18 的 MSVC STL 14.52 要求
  Clang 22+，镜像自带的 LLVM 20 会触发 STL1000 编译失败）。
- C API 日志等级入口（`origin_log_level_full_name` / `origin_log_level_abbr_name` /
  `origin_logging_set_level_all` / `origin_logging_flush_on_all`）对非法枚举不再抛异常；
  sink 写/刷失败改用强制调试日志上报，并检查 `FileWriter` / 流的结果，避免运行时级别
  设为 OFF 时静默丢失（LOGGING-004/005）。
- `common` / `logging` 的所有 `extern "C"` 入口统一加异常保护：指针返回 `nullptr`、
  `bool` 返回 `false`、`LogLevelC` 返回 `OFF`，`void` 入口吞掉异常，异常不再穿出 C ABI
  （COMMON-010、CROSS-001）。`origin_debug_logger_log` 在 `format == nullptr` 时回退到
  `stderr` 固定文本。
- C API 文件 sink 创建入口（`origin_create_basic_file_sink` /
  `origin_create_daily_file_sink` / `origin_create_rotating_file_sink`）在 `file == nullptr`
  时返回 `NULL`；`origin_create_rotating_file_sink` 构造 `RotatingFileSink`，并补充对应
  C API 测试。
- `get_entry_type` 改用 `symlink_status(path, ec)`，不再用会抛异常的 `fs::exists`；
  断链 symlink 保留链接类型，FIFO/SOCKET 分开映射，系统错误统一经
  `to_error_code` 转换（UTILS-004/005）。`copy_file` / `rename_file`
  不再忽略目标路径探测错误（UTILS-006）。
- 路径辅助函数（`join_paths`、`to_absolute_path`、`get_parent_path`、`get_filename`、
  `get_stem`、`get_extension`、`is_absolute_path`）不再让 `std::filesystem`
  异常穿出；值返回版本失败时返回空串或 `false`（UTILS-007）。
- `filesystem` / `date_time` / `process` / `thread` / `file_writer` / `strings`
  的 `ErrorCode` 返回接口统一加 `[[nodiscard]]`（UTILS-008）；新增
  `ErrorCode get_now_date_time(DateTimeSt&)`，值返回版本委托它（UTILS-009）。
- `ConcurrentBlockingQueue::at/operator[]` 改为持锁返回元素拷贝，不再返回解锁后的引用
  （CONTAINER-006）；sink 的 `log/flush` 增加 `catch (...)`，非 `std::exception`
  异常也会被上报（LOGGING-013）。
- `FileWriter` 的写入、刷新、关闭错误直接随返回值返回；`close()` 也返回 `ErrorCode`，
  不再使用 `get_last_error()`（UTILS-010/011）。`write_text_file` 打开、写入、关闭失败统一使用
  `generic_category()` + errno，errno 为 0 时回退 `ERR_FILESYS_IO_ERROR`，并记录失败日志
  （UTILS-014）；`file_exists` / `dir_exists` 文档说明权限错误也返回
  `false`（UTILS-016）。
- 旋转文件 sink 在 `reopen` 失败时上报并抛 `runtime_error`（LOGGING-008）；
  默认日志文件机制随后整体移除，不再隐式解析路径（LOGGING-009 随之关闭）；
  `SinkImplBase` 的 `_paramStr` 构造后只读，移除无锁
  写入口（LOGGING-010）；`BasicFileSinkImpl` 保留路径解析/打开的具体错误
  （LOGGING-014）。
- 补充容器非平凡类型生命周期、容量边界、`clear` 唤醒，以及 C API 异常与 sink
  失败路径测试（CONTAINER-011、CROSS-002）；真实磁盘写满/权限拒绝/旋转失败注入
  仍缺失，`LOGGING-012` 保持 `partial`。
- 补齐 `ERR_COMM_PARAM_OUT_OF_RANGE` 文案并修正 `Unknown` 拼写；`MAKE_ERROR` 对
  module/type/id 做 16 位掩码，超宽值不再污染相邻字段（COMMON-004/005）。
- 公共宏层收敛：MinGW 归入 GCC 家族；删除把 `thread_local` 重定义为 `__thread`
  的降级分支；`ATTR_ALIGNED` 支持 MSVC；删除未使用的 `ATTR_USED/PURE/CONST/WEAK`
  和 `SUPPRESS_LOSSY_CONVERSION_WARNING`，新增成对 `ORIGIN_WARNINGS_PUSH/POP`；
  构建类型宏在独立包含头文件时补默认值（COMMON-006/007/008、CROSS-003）。
- Windows 类型头不再包含 `<windows.h>`，`ProcessId`/`ThreadId` 改用同宽的
  `unsigned long`，避免公共头宏污染（COMMON-009）。
- `va_list_to_string` 增加空指针、缓冲区长度和 `vsnprintf` 返回值校验；
  `remove_cvref_t` 改用 C++17 可实现的写法（COMMON-011/012）。
- `is_path_too_long` 在 Windows 按 UTF-16 码元计数；`get_executable_path` 的 Windows 分支
  改用 `GetModuleFileNameW`、动态扩容并输出 UTF-8；`get_file_modify_time` 的
  UTF-8→UTF-16 转换失败返回 `ERR_FILESYS_PATH_INVALID`（UTILS-012/013/015）。
- `to_error_code` 的非成功转换日志由 `TRACE` 提升为 `WARN`，默认 `INFO` 级别下可见；
  调用方仍保留错误上报，Debug 下可能出现重复（与 LOGGING-011 的降噪取舍相反）。
- `copy_file` / `rename_file` 通过 `utf8_to_path` 转换源/目标路径，并分别使用带
  `std::error_code` 的 `fs::copy_file` / `fs::rename` 重载，修复 Windows 下非 ASCII 路径
  按 ACP 处理的问题；源/目标非法 UTF-8 返回 `ERR_FILESYS_PATH_UTF8_INVALID`。
- `read_text_file` / `read_binary_file` 通过 `utf8_to_path` 转换路径并使用 `fs::path`
  打开，修复 Windows 下非 ASCII 路径按 ACP 处理的问题；路径非法 UTF-8 返回
  `ERR_FILESYS_PATH_UTF8_INVALID`；`read_binary_file` 改为二进制模式读取；
  `read_text_file` 分块读取并检查流状态，读取流错误返回 `ERR_FILESYS_IO_ERROR` 且不修改出参。

### 新增

- `docs/integration.md`：下游集成指南（`find_package` / `FetchContent` / `add_subdirectory` /
  vcpkg 的用法、版本锁定策略、常见问题）。

- `script/load_msvc_env.ps1`：用 `vswhere` 定位 Visual Studio，执行 `vcvarsall.bat`
  把 PATH / INCLUDE / LIB 导入当前 PowerShell 会话（支持 `-Architecture x86`），
  之后可直接 `cmake --preset=msvc_x64_debug`；bash 侧继续用 `load_msvc_env.sh`。
- 测试工程统一：新增 `origin_add_component_tests(<lib>)` CMake 函数，组件测试只需
  列出源文件；CTest 默认以 `--gtest_shuffle` 运行，尽早暴露测试间的顺序依赖。

### 升级指南（1.0.x → 2.0.0）

本版含源码级不兼容变更（1.1.0 未发布，直接从 1.0.x 升到 2.0.0），升级时按下面几项调整：

1. **头文件路径**
   - `origin/utils/{filesystem_utils,date_time_utils,thread_utils,process_utils,string_utils}.h`
     改为 `origin/<domain>/<domain>.h`（如 `origin/filesystem/filesystem.h`）；
   - `file_writer.h` 改为 `origin/filesystem/file_writer.h`。
2. **命名空间**：`origin::string` 改为 `origin::strings`（头文件 `origin/strings/strings.h`）。
3. **错误返回**：可失败接口统一返回 `ErrorCode`，需要产出值的接口用末尾出参：

   ```cpp
   // 1.0.x
   const std::string text = origin::filesystem::read_text_file(path);

   // 2.0.0：ErrorCode 版
   std::string content;
   if (origin::filesystem::read_text_file(path, content) != ERR_COMM_SUCCESS) { /* ... */ }

   // 2.0.0：值返回便捷版（失败返回空串，不需要错误详情时用）
   const std::string text2 = origin::filesystem::read_text_file(path);
   ```

4. **filesystem 写操作**：`create_file` / `delete_file` / `copy_file` / `rename_file` /
   `write_text_file` / `create_dir` / `delete_dir` 由 `bool` 改为 `ErrorCode`，
   `if (delete_file(p))` 改成 `if (delete_file(p) == ERR_COMM_SUCCESS)`。
5. **移除的接口**：公共 `get_thread_last_err*`（线程局部错误状态）已删除，错误码只随返回值传递。
6. **date_time 默认参数**：`ErrorCode` 版格式化接口没有默认参数，需显式传 `format` / `timeZone`；
   不想写这些参数时用值返回重载（保留 `format = kDefaultTimeFmt`、`timeZone = TimeZone::Local`）。
7. **并发队列只读访问**：`ConcurrentBlockingQueue::at` / `operator[]` 改为返回元素拷贝，
   不再返回 `const T&`；原先用 `auto&` 绑定的代码改为 `auto`，大对象请改用 `dequeue`。
8. **FileWriter 写接口**：构造即打开，路径/打开失败抛异常；`write` / `write_line` /
   `flush` / `close` 返回 `ErrorCode`，调用方需检查返回值；不再有 `open()` 或
   `get_last_error()`。
9. **默认日志路径**：已移除默认日志文件机制和内部 `get_default_log_file`；
   `BasicFileSink` / `DailyFileSink` / `RotatingFileSink` 必须显式传入 `file`，
   原先依赖无参构造的代码改为自行决定日志路径，例如
   `create_sink<BasicFileSink>("logs/app.log")`。
10. **`[[nodiscard]]`**：`ErrorCode` 返回接口现在标记为 `[[nodiscard]]`，忽略返回值会触发
    编译器警告；确实不需要错误详情时显式写 `(void)`。C ABI 入口不再让 C++ 异常穿出，
    失败时返回 `nullptr` / `false` / `OFF` 或静默返回。
11. **公共宏**：删除 `ATTR_USED` / `ATTR_PURE` / `ATTR_CONST` / `ATTR_WEAK` 和
    `SUPPRESS_LOSSY_CONVERSION_WARNING`；需要局部抑制警告时改用成对的
    `ORIGIN_WARNINGS_PUSH` / `ORIGIN_WARNINGS_POP`。MinGW 下 `COMPILER_GCC` 现在也为 `1`。
12. **版本匹配**：`OriginConfigVersion.cmake` 使用 `SameMinorVersion`，下游改为
    `find_package(Origin 2.0 CONFIG REQUIRED)`；SOVERSION 从 1 变为 2（Linux/macOS 为 `.so.2`）。
13. **错误码模型收紧**：删除 `ErrorSeverity`、`ERR_SEV_*`、`ERR_SEVERITY_MASK/SHIFT`，
    并合并 `module`/`type` 为 `category`；自定义错误码由
    `MAKE_ERROR(severity, module, type, id)` 改为 `MAKE_ERROR(category, errId)`，类别 ID 见
    `COMMON_CATEGORY_ID` / `DATE_TIME_CATEGORY_ID` / `FILESYS_CATEGORY_ID` /
    `CONTAINER_CATEGORY_ID`。`0`（`ERR_COMM_SUCCESS`）仍表示成功，其余任何值都表示错误；
    需要区分警告与致命错误时改用日志级别或异常。container 的 `container_error_code.h` 与
    `get_container_err_msg` 已删除，改从 `origin/common/error/error_codes.h` 包含并用
    `get_error_message` 取文案。错误码宏按类别拆分：日期时间码改为 `ERR_DATE_TIME_*`，
    文件系统码改为 `ERR_FILESYS_*`。`common_error_code.h`、`utils_error_code.h` 及
    `get_comm_err_msg` / `get_utils_err_msg` 已删除，统一包含
    `origin/common/error/error_codes.h` / `error_message.h` 并调用 `get_error_message`。
14. **调试日志接口**：原 `origin_get_debug_logger_level` / `origin_set_debug_logger_level` /
    `origin_debug_logger_should_log` / `origin_debug_logger_log` 与 `OriginDbgLvl` /
    `ORG_DBG_LVL_*` 改为 `origin::debug::DebugLogger::instance()` 的 `get_level` / `set_level` / `should_log` /
    `log` 与 `origin::debug::Level::*`；C 侧对应接口为
    `origin_debug_logger_get_level` / `origin_debug_logger_set_level` /
    `origin_debug_logger_should_log` / `origin_debug_logger_log`；`ORIGIN_DEBUG_ERR` 改名为
    `ORIGIN_DEBUG_ERROR`，通用日志宏 `ORIGIN_DEBUG_LOGGER` 改名为 `ORIGIN_DEBUG_LOGGER_LOG`，
    新增 `ORIGIN_DEBUG_LOGGER()` 获取单例（其余 `ORIGIN_DEBUG_*` 宏不变）。
    C 调用方改为包含 `origin/common/debug/debug_logger_c.h`，使用 `OriginDebugLevel` /
    `ORIGIN_DEBUG_LEVEL_*` 与 `ORIGIN_DEBUG_C_*` 宏（错误级别宏为 `ORIGIN_DEBUG_C_ERROR`）。

## [1.0.1] - 2026-11-14

### 变更

- 版本号来源改为树内的 `ORIGIN_VERSION_FILE`，解析逻辑抽到 `cmake/project_version.cmake`；
  CI 从"注入"改为"校验 tag 与之一致"；
  非发布构建自动追加 `-dev+g<sha>`，本地构建不再谎报为已发布版本。
- CI 修复 Windows 下 `-DORIGIN_VERSION=1.0.0` 被 pwsh 拆成两个参数导致 configure 失败；
  矩阵改为显式 include 列表，并新增 `win_clang_cl_debug` 构建。
- 版本信息的公开接口收敛到 Common 一套：删除 `utils` / `logging` / `container` 各自的
  `version.h` 与 `version()` / `build_time()` / `compiled_build_time()` 入口，删除
  `origin::build_time()`。
- 构建时间不再暴露：它取自 configure 阶段（增量重建后不会更新），且会让同一份源码
  产生不同二进制，妨碍可复现构建。
- C 接口的版本查询从 logging 挪到 Common：删除 `origin_logging_version()` / `origin_logging_build_time()`，
  改用 `origin/common/c/version_c.h` 的 `origin_c_abi_version()`（C ABI 版本）、`origin_version()`、
  `origin_version_commit()`（扁平 getter，供 C#/Python 等绑定使用）。
- `origin::logging::version()` 这类写法统一改为 `origin::version()`。
- 顶层接入 CPack：`CPACK_GENERATOR=ZIP;TGZ`，包名 `origin-<完整版本>-<preset>`，
  输出目录由 `CPACK_PACKAGE_DIRECTORY` 指定（默认 `out/pkg/<preset>`，`-B` 可覆盖）；
  cpack 按 install 规则自行装到 staging，不依赖 `out/install`。
- `cmake_tools.sh` 的 `--install` 语义由"安装 component"改为"指定安装前缀"
  （`--install=<prefix>`，默认 `out/install/<preset>`）；仅当目标目录是 Origin 安装树时才清空。
- `cmake_tools.sh` 日志统一为英文；Windows 平台识别兼容 MSYS2 / Cygwin（`MSYS_NT-*`）。

### 新增

- `cmake_tools.sh --pkg[=<out-dir>]`：调用 CPack 生成 `origin-<完整版本>-<preset>.zip`
  （Windows 上不依赖外部 `zip` 命令），默认输出到 `out/pkg/<preset>`，打包后清理 `_CPack_Packages`。
- `CMakePresets.json` 新增 `packagePresets`：`cpack --preset msvc_x64_debug_pkg`
  （以及 `linux_gnu_*_pkg` / `darwin_clang_*_pkg`）可直接打包，免去手写 `--config` 路径。
- `cmake_tools.sh --gtest-target=<name>`：只跑指定的测试进程（默认聚合进程 `test_origin`）；
  配合 `--gtest=<filter>` 过滤用例，`--gtest=list` 列出用例。
- Windows Debug 构建随安装树一起安装 PDB（`$<TARGET_PDB_FILE>`），可单步进入库代码。
- 构建树新增 `Origin::Common` / `Origin::Utils` / `Origin::Logging` 别名，与安装树写法一致。
- `cmake_configure.conf` 新增 `project_version_full`（完整版本，含 `-dev+g<sha>`）与
  `cpack_package_directory`；`common_func.sh` 新增 `create_dir`。
- Windows 下的 DLL 嵌入 `VERSIONINFO` 资源（`cmake/version.rc.in` + `cmake/version_resource.cmake`）：
  资源管理器与 `GetFileVersionInfo()` 能看到文件/产品版本，数值部分取 `1.0.1.0`，
  字符串部分带开发后缀（如 `1.0.1-dev+g3df8f84-dirty`）。
- `origin::build_info()`：结构化返回 `version` / `commit` / `dirty`，需要分字段上报时
  不必解析版本字符串；C 侧对应 `origin_version()` / `origin_version_commit()`。
- 版本头只保留语义化版本：`ORIGIN_VERSION_STRING` / `origin::compiled_version()` 形如 `1.0.1`；
  开发版后缀（`-dev+g<sha>[-dirty]`）移到生成头 `origin/build_info.h`，由 `origin::version()` 体现。
  这样每次提交与 reconfigure 都不再改动 `version.h`，避免全量重编。
- `origin::headers_match_binary()`：判断头文件版本与运行期库版本是否一致，用于发现"头/库混装"。
- 版本信息测试：锁定宏与 `Version` 字段一致、头/库一致、C ABI 版本与 getter 一致。
- `script/check_clang.sh`：按平台选择 clang debug preset，一条命令完成 configure / build / ctest。

## [1.0.0] - 2026-11-11

### 新增

- `apply_all(fun)`：遍历所有已注册 logger 的通用入口。基于快照实现，回调执行期间不持有注册表锁，
  可以在回调里安全调用 `get_logger` / `register_logger` / `remove_logger` 等接口。
- `log_all(source, level, ...)`：向所有已注册 logger 广播同一条日志，消息只格式化一次，
  返回通过各级别过滤的 logger 数量。提供「格式化字符串 / 字符串 / 字面量」三种重载。

### 行为变更

- `sink` 的默认级别由 `INFO` 改为 `TRACE`（与 spdlog 一致），即 sink 默认不再过滤，
  由 logger 这一层单独决定级别；依赖「sink 默认挡住低级别日志」的代码会看到更多输出。
- `set_level_all` / `flush_on_all` / `set_pattern_all` / `set_formatter_all` / `flush_all`
  统一为快照语义：遍历期间新注册的 logger 不会命中，被移除的 logger 在本次调用内仍然存活
  （此前为持锁遍历，会阻塞注册并存在回调死锁风险）。
- 移除 C 侧的 logger 枚举接口，C API 只保留具名操作；需要遍历请使用 C++ 的 `apply_all`。

### 修复

- 批量接口在持锁状态下调用 `apply_all`，因 `_loggerMapMtx` 为非递归锁而发生自我死锁。
- `apply_all` 的形参改为 `const std::function<...>&`，修复 clang 下 lambda 临时对象无法绑定非 const 引用的问题。
