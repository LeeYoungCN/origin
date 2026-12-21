# 编码规范

本文件约定 Origin 的命名与编码风格。格式细节以仓库根的 `.clang-format` / `.editorconfig` 为准，静态检查以 `.clang-tidy` 为准，本文件不重复这些配置，只补充它们未覆盖的命名和写法约定。

## 命名

| 对象 | 风格 | 示例 |
|---|---|---|
| 源文件、目录 | `snake_case` | `file_writer_impl.cpp`、`test_file_writer_mt.cpp` |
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
- 测试夹具类名用 `Test` 前缀 + 被测对象（`TestFileWriterMt`）；测试用例名按模块沿用现有风格：`logging` / `common` / `container` 用 `snake_case`，`utils` 用 `PascalCase`，新模块默认 `snake_case`。
- 常量、枚举、宏的最终判定以声明关键字为准（`constexpr` / `const` / `enum` / `#define`），命名只是可读性约定。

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

## 存量偏差与迁移

新代码和新增文件直接按本规范执行；修改旧文件时只对齐本次改动涉及的部分，不做纯命名的大批量重构提交。已知待迁移项：

- `EntryType` 的枚举值仍为全大写（`NONEXISTENT` 等），应改为 `PascalCase` 以对齐其他 `enum class`；
- `date_time_types.h` 的非限定枚举值 `UTC` / `LOCAL` 缺少类型前缀，后续迁为带前缀枚举或 `enum class`；
- `thread_utils.cpp` 的 `g_threadName` 与 `snake_case` 不一致，触及该文件时顺手调整；
- `debug_logger.cpp` 函数内局部常量 `FILETIME_HIGH_SHIFT_BITS` 为全大写，触及该文件时改为 `kPascalCase`；
- 其他模块测试（`utils` / `container` 等）仍有 `m_` 前缀、前导下划线成员和驼峰局部变量（`logging` 测试已迁移），触及对应文件时统一为 `snake_case` / 尾下划线。
