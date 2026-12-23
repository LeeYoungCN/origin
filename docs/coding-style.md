# 编码规范

本文件约定 Origin 的命名与编码风格。格式细节以仓库根的 `.clang-format` / `.editorconfig` 为准，静态检查以 `.clang-tidy` 为准，本文件不重复这些配置，只补充它们未覆盖的命名和写法约定。

## 命名

| 对象 | 风格 | 示例 |
|---|---|---|
| 源文件、目录 | `snake_case` | `file_writer_impl.cpp`、`file_writer_test.cpp` |
| 命名空间 | 全小写 `snake_case`；根命名空间 `origin`，内部实现放 `detail` | `origin::filesystem::detail` |
| 类型（`class` / `struct` / `enum class` / `using` 别名） | `PascalCase`；缩写按单词处理 | `FileWriter`、`PathType`、`XmlParser` |
| 函数、方法 | `snake_case` | `create_directory`、`write_line` |
| 局部变量、函数参数 | `snake_case` | `writer_count` |
| 私有/受保护数据成员 | `snake_case` + 尾下划线 | `file_`、`stream_`、`mtx_` |
| 公开数据成员（含结构体字段） | `snake_case`，不加后缀 | `logger_name` |
| 编译期常量（`constexpr` 等） | `kPascalCase` | `kWriterCount`、`kMaxRetryCount` |
| 运行期只读的 `const` 变量 | `snake_case`，不加 `k` | `const std::string name = read_config();` |
| C 风格枚举值、错误码、C ABI 常量 | `UPPER_SNAKE_CASE` + 模块/类别前缀 | `ERR_SEV_SUCCESS`、`COMM_ERR_ID_PARAM_NULL`、`ORG_DBG_LVL_INFO` |
| C++ `enum class` 枚举值 | `PascalCase` | `PathType::File`、`LogLevel::Info` |
| 宏 | 尽量避免；必须时 `UPPER_SNAKE_CASE` | `ORIGIN_BUILD_DEBUG` |

补充约定：

- `k` 前缀只表示“值固定的 C++ 编译期常量”，不表示作用域：函数内的 `constexpr` 局部常量同样用 `kPascalCase`，但初始化来自运行期的 `const` 变量仍用 `snake_case`，不要命名为 `k` 形式；也不要用全大写命名普通常量（宏、C 风格枚举值除外）。
- 命名空间全小写、按模块命名，不对外使用缩写（如 `origin::fs`）；头文件中禁止 `using namespace`。
- 同一枚举内部不要混用风格：`enum class` 内的值统一 `PascalCase`，C 风格枚举统一全大写带前缀。
- 全局/`thread_local` 可变状态尽量避免；确实需要时放在匿名命名空间，名称用 `snake_case`（可选 `g_` 前缀提示共享状态），不得随意增加新的可变全局。
- 测试相关命名（测试套、夹具、用例、参数化前缀、测试命名空间）见下方“测试命名”。
- 常量、枚举、宏的最终判定以声明关键字为准（`constexpr` / `const` / `enum` / `#define`），命名只是可读性约定。
- 命名规则已通过 `.clang-tidy` 的 `readability-identifier-naming` 接入检查；C 风格枚举值（`UPPER_SNAKE_CASE`）与 `enum class` 枚举值（`PascalCase`）共用 `EnumConstant` 一项、无法按类别区分，这两类及运行期 `const` 变量仍按本表人工遵守。

### 构建产物命名

| 对象 | 风格 | 示例 |
|---|---|---|
| 动态库产物名 | 全小写 `snake_case`，`origin_<component>`；Debug 加 `d` 后缀 | `origin_common`、`origin_utilsd` |
| Windows DLL / 导入库 | MSVC 无前缀；MinGW 沿用 CMake 默认 `lib` 前缀 | MSVC：`origin_common.dll`、`origin_common.lib`；MinGW：`liborigin_common.dll`、`liborigin_common.dll.a` |
| Linux / macOS 共享库 | 工具链自动加 `lib` 前缀与版本后缀 | `liborigin_common.so.2`、`liborigin_common.2.dylib` |
| CMake 本地 target 名 | 全小写 `snake_case`，与产物名一致 | `common`、`utils`、`container` |
| 导出 target 名 | 包命名空间 `Origin::` + 本地 target 名 | `Origin::common`、`Origin::utils`、`find_package(Origin)` |

补充约定：

- 产物名由 `cmake/origin_component.cmake` 的 `OUTPUT_NAME` 统一生成，各组件不要单独覆盖；本地 target 名、导出 target 名与产物名保持一致（`common` ↔ `Origin::common` ↔ `origin_common`）。
- `find_package(Origin)` 包名与组件 target 名解耦：下游只使用 `Origin::common` 等导出名，旧的大驼峰 target 名 `Common` / `Origin::Common` 已移除，不保留兼容 alias。
- Windows 与 Unix 使用同一个 `OUTPUT_NAME`，不覆盖工具链的 `PREFIX`：MSVC 下为 `origin_common.dll`，MinGW 下为 `liborigin_common.dll`；版本资源 `OriginalFilename` 跟随实际文件名。

### 测试命名

以 GoogleTest 生态的通行做法为准：套名和用例名都用 `PascalCase`、**不含下划线**，用例名写成“场景 + 预期结果”的行为描述。

| 对象 | 风格 | 示例 |
|---|---|---|
| 测试套名（`TEST` / `TEST_F` / `TEST_P` 第一个参数） | `PascalCase`，`<被测对象或主题>Test` | `FileWriterStTest`、`RootLoggerCTest`、`LoggingApiTest` |
| 夹具类名 | 与测试套名完全一致；共享基类夹具用 `<主题>TestBase` | `FileWriterStTest`、`FilesystemTestBase` |
| 测试用例名（第二个参数） | `PascalCase`，描述“场景 + 预期结果” | `OpenEmptyPathThrowsInvalidArgument`、`WriteAfterCloseReturnsNotOpen` |
| 参数化实例前缀（`INSTANTIATE_TEST_SUITE_P` 第一个参数） | `PascalCase` 语义名，描述参数维度；平台特供用例把平台范围写进前缀（如 `Linux`），并配合 `#if` 限定编译平台 | `Day`、`Format`、`MillisFormat` |
| 测试根目录与功能目录 | `src/libs/<module>/tests/`；按被测功能分 `<area>/`，目录名 `snake_case`，不加 `test_` 前缀；单一主题模块可直接放 `tests/` | `tests/date_time/`、`tests/filesystem/file/`、`tests/loggers/` |
| 测试文件 | `<被测对象或测试套>_test.cpp`，与测试套名对应；单线程/并发变体用 `_st_test.cpp` / `_mt_test.cpp` | `file_writer_st_test.cpp`、`logging_mpmc_test.cpp` |
| 测试辅助代码 | 放 `tests/detail/`，命名 `<area>_test_base.h` / `<area>_test_util.h`，不加 `test_` 前缀 | `filesystem_test_base.h`、`date_time_test_util.h` |
| 测试可执行文件 / CTest 用例 | `<module>_test`（小写 `snake_case`），聚合入口 `origin_test`；内部 OBJECT 目标 `<module>_test_obj`，同样不加 `test_` 前缀 | `common_test`、`utils_test`、`origin_test` |
| 测试命名空间 | `<module>_test`；按区域细分用 `<module>_test::<area>_test` | `common_test`、`container_test::blocking_queue_test`、`utils_test::date_time_test` |
| 禁用用例 / 死亡测试 | 禁用用例加 `DISABLED_` 前缀；死亡测试套名以 `DeathTest` 结尾 | `DISABLED_OpenFailsOnReadOnlyDir`、`LoggerDeathTest` |

补充约定：

- 套名和用例名不写 `_`：GoogleTest 会把 `TEST(Suite, Name)` 展开成 `Suite_Name_Test` 类名，含 `_` 容易触发 C++ 保留标识符或重名冲突（GoogleTest FAQ 明确建议避免）。测试**文件名**和**命名空间**仍用 `snake_case`。
- `TEST_F` / `TEST_P` 的套名必须与夹具类名一致；改套名时同步改夹具类、基类继承、`INSTANTIATE_TEST_SUITE_P` 的套名参数。
- 用例名不要以 `Test` 开头或结尾（套名已含 `Test`）；避免 `case`、`Works`、`Basic`、`Test1` 这类无信息量名称；不要把被测函数名原样搬过来。
- 缩写按单词处理（`C Api` → `CApi`、`Mpmc`），除非是既有类型名（如 `LoggingMPMCTest` 保留 `MPMC`）。
- 参数化实例前缀会拼在套名前显示（`Prefix/SuiteName.CaseName`），必须全局唯一；`CaseName` 由 `PrintToStringParamName` 或自定义 `name_generator` 生成，同样保持可读。
- 测试文件、目录和测试可执行文件都不使用 `test_` 前缀：`tests/` 已标明测试用途，目录按功能、文件按被测对象或测试套命名，进程按 `<module>_test` 命名。测试入口固定为 `tests/main.cpp`，测试源码直接放在 `tests/` 或 `tests/<area>/`，不再套一层 `tests/src/`。
- 一个测试文件对应一个测试套或同一被测对象的一组套；文件头 `@file` 与真实文件名一致。
- 测试文件放哪、如何注册见 [`testing.md`](testing.md) 3.1、3.2 节。

## 格式与文件

- 缩进 4 空格、行宽 100、括号与指针对齐等以 `.clang-format` 为准；提交前按需运行 `./script/format_all.sh`。
- 源码统一 UTF-8、LF 换行，由 `.gitattributes` 和 `.editorconfig` 保证。
- 文件头按 [`header-conventions.md`](header-conventions.md)：只写 `@file` / `@brief` / `@details`，不写作者、版本、日期、版权。
- 公共头文件放 `src/libs/<module>/include/origin/...`，实现放 `src/libs/<module>/src`，分层约束见 [`../AGENTS.md`](../AGENTS.md) 和 `./script/check_layers.sh`。

## 写法约定

- 使用 C++20；C 源文件使用 C23。
- 优先使用 RAII；避免裸 `new/delete` 和长期持有裸指针；异步回调明确生命周期归属。
- 可失败接口返回 `ErrorCode` + 错误文本，并尽量提供值返回重载；错误码接口加 `[[nodiscard]]`；调用方显式处理或显式丢弃。
- C ABI 入口必须捕获所有异常，不暴露 STL 类型；跨 DLL / 跨语言边界使用 UTF-8 `std::string`，明确字符串所有权与释放方。
- 库代码不打业务日志；调试日志统一带 `文件:行号[函数]`。
- 注释解释“为什么”而不是复述代码；与实现细节强相关的取舍写在代码旁边的注释里，不堆在文档外的地方。
- 涉及错误码、日志、异常边界或 `utils` / `logging` 的改动，先按 [`audit/README.md`](audit/README.md) 流程处理。

## Shell 脚本约定

- 脚本变量中的布尔值用数字表示：`1` 为 true，`0` 为 false；用 `if [ "${flag}" -eq 1 ]` 判断为真。布尔变量初始化时就显式赋 `0` 或 `1`。
- 进程、命令和函数的退出码沿用 POSIX 约定：`0` 表示成功/真，非 `0` 表示失败/假；`return 0` / `return 1` 与变量布尔的取值方向相反，不要混用在同一语义里。
- 传给 CMake 的 `-D` 开关保持 `ON` / `OFF` 字符串，在调用边界由脚本内部的 `1` / `0` 转换，脚本内部不混用 `ON` / `OFF` 布尔变量。

## 存量偏差与迁移

新代码和新增文件直接按本规范执行；修改旧文件时只对齐本次改动涉及的部分，不做纯命名的大批量重构提交。当前无已知待迁移项；测试命名（套名、夹具、用例名、命名空间）已于 2026-12-21 统一为 `PascalCase` 套名/用例名和 `<module>_test` 命名空间，测试文件与目录于 2026-12-21 统一为 `tests/<area>/` 与 `<name>_test.cpp`，动态库产物名于 2026-12-21 统一为全小写 `origin_<component>`。
