# Origin 待办任务

> 记录尚未开始的工程任务和优先级，不替代 [审计记录](audit/README.md) 或 GitHub issue。
> 最后更新：2026-12-20。

## 优先级定义

- **P1**：阻断性问题，包括并发正确性、构建或 CI 失败，可能造成数据竞争、内容损坏或阻断验证。
- **P2**：接口行为、错误语义、跨平台路径处理或测试组织需要处理的问题。
- **P3**：可维护性整理。

## 当前待办

| 优先级 | 任务 | Issue | 说明 |
| --- | --- | --- | --- |
| P2 | 迁移 `test_error_code_api.cpp` 中的遗留用例 | [#4](https://github.com/LeeYoungCN/origin/issues/4) | filesystem 遗留用例已迁移到 `test_filesystem/` 对应文件（`get_file_info` → `file/test_file_info.cpp`、`is_path_too_long` → `path/test_path.cpp`），重复用例已删除；剩余 Common / Strings / DateTime 用例待后续归类，文件清空后再删除。 |
| P2 | Logging 文件 sink 通过 `list_directory` 适配 UTF-8 路径 | [#15](https://github.com/LeeYoungCN/origin/issues/15) | daily/rotating sink 的 `init_file_queue()` 直接使用 `directory_iterator(_directory)` 与 `.string()`；新增公共 `list_directory` 接口，内部完成 UTF-8 ↔ 原生路径转换，补充非 ASCII 路径测试。 |
| P2 | debug 日志支持设置输出方式 | [#16](https://github.com/LeeYoungCN/origin/issues/16) | 当前 `debug_logger` 只写 stdout/stderr；Qt GUI 等无控制台场景看不到日志，控制台输出也无法长久留存。计划支持设置输出方式（如文件、控制台等），解决无法打屏和无法长久记录的场景；接口形态与重定向/追加语义待定。 |
| P2 | 补充 `FileWriter` 并发回归测试 | [#7](https://github.com/LeeYoungCN/origin/issues/7) | #2 的锁修复暂无多线程用例，需覆盖 `write` / `write_line` / `flush` / `size` / `close` / `reopen` 的并发调用。 |
| P2 | 增加 BasicFileSink / RotatingFileSink / DailyFileSink 并发测试 | [#19](https://github.com/LeeYoungCN/origin/issues/19) | 三个文件 sink 依赖 `SinkImplBase::_sinkMtx` 串行化 `log()` / `flush()` 与 rotate，现有并发用例（`test_logging_mpmc.cpp`）只覆盖 logger / TaskPool 层，且用内存 mock sink 校验，写出的文件未读回。需补 sink 层多生产者并发写、并发 flush、rotate 与写入交错的用例，验证锁串行化下不出现内容交错、丢失或死锁，并读回文件校验落盘内容。 |
| P3 | 评估拆分文件读写实现 | [#12](https://github.com/LeeYoungCN/origin/issues/12) | `file.cpp` 中的 `write_file_impl`、`read_file_impl` 及四个公开读写入口较集中；评估是否拆到独立 `.cpp`，先看复杂度与收益，避免无必要拆分。 |
| P3 | 清理 `FileWriterImpl` 的 `throw_file_writer_error` | [#13](https://github.com/LeeYoungCN/origin/issues/13) | 匿名命名空间辅助函数固定日志/消息为 “Open file failed”，却被路径非法、目标非文件、创建目录失败等场景复用；错误分类、日志和异常消息拼接集中在一个函数。建议改为传入操作上下文/错误类别，统一消息和异常映射，保持现有对外异常类型与约定文本。 |
| P3 | 重构 filesystem 路径接口，避免重复转换 | [#14](https://github.com/LeeYoungCN/origin/issues/14) | `FileWriterImpl` 及 filesystem 公共接口大量接收 `std::string_view`，同一条路径在 `make_absolute_path`、`utf8_to_path`、`get_entry_type`、`create_directory`、`get_file_size` 等调用中重复校验/转换；需评估模块结构，提取以 `std::filesystem::path` 为入参的模块内公共函数，同时保持公共 API 的 UTF-8 边界。 |
| P3 | 提取控制台输出代码页设置为对外公共接口 | [#17](https://github.com/LeeYoungCN/origin/issues/17) | 4 个测试 `main.cpp` 各自重复一份 `ConsoleOutputCodePageGuard`（记录 `GetConsoleOutputCP()` → 切 UTF-8 → 析构恢复）。Origin 是通用基础库，下游宿主也可能需要显式控制控制台输出代码页，考虑在 `Common` 层提供独立对外接口，与 `debug_logger` 解耦；接口形态（C++ guard / C ABI）、错误模型、POSIX 语义、放置位置均待定。 |
| P3 | 收敛各测试进程重复的 `main` 实现 | [#18](https://github.com/LeeYoungCN/origin/issues/18) | 聚合与三个组件测试各有自己的 `main.cpp`，Windows SDK 头文件块、调试级别基线、版本检查、`InitGoogleTest` / `RUN_ALL_TESTS` 等大量重复；入口层改动需同步 4 份，易漏改且风格漂移。未来可抽公共测试入口/共享头，用回调承载 logging 的目录初始化与清理。 |
| P3 | 新增按行读取文本文件的公共接口 `read_lines` | [#20](https://github.com/LeeYoungCN/origin/issues/20) | 当前 `read_text_file` 只返回整串，按行处理需调用方自行切分（`test_file_writer_mt.cpp` 已有此需求，#19 sink 并发测试读回校验还会再需要）。评估在 `filesystem` 新增 `read_lines(path, out)` + 值返回重载，跨平台统一 LF / CRLF 行尾、空行保留、末尾换行不产生空行、末行无换行也作为一行；是否同时暴露纯 `split_lines`、流式读取等形态待定。 |

## 相关文件

- `src/libs/utils/include/origin/filesystem/filesystem.h`
- `src/libs/utils/include/origin/filesystem/file_writer.h`
- `src/libs/utils/src/filesystem/detail/file_writer_impl.cpp`
- `src/libs/utils/src/filesystem/file.cpp`
- `src/libs/utils/src/filesystem/detail/path_encoding.hpp`
- `src/libs/logging/src/sinks/detail/rotating_file_sink_impl.cpp`
- `src/libs/logging/src/sinks/detail/daily_file_sink_impl.cpp`
- `src/libs/logging/src/sinks/detail/basic_file_sink_impl.cpp`
- `src/libs/logging/src/sinks/detail/sink_impl_base.cpp`
- `src/libs/logging/tests/src/test_logging_mpmc.cpp`
- `src/libs/utils/tests/src/test_filesystem/file/test_file_*.cpp`
- `src/libs/utils/tests/src/test_filesystem/file/test_file_read.cpp`
- `src/libs/utils/tests/src/test_filesystem/entry_type/test_entry_type.cpp`
- `src/libs/utils/tests/src/test_error_code_api.cpp`
- `src/libs/common/include/origin/common/debug/debug_logger.h`
- `src/libs/common/src/debug/debug_logger.cpp`
- `src/tests/main.cpp`
- `src/libs/common/tests/main.cpp`
- `src/libs/utils/tests/main.cpp`
- `src/libs/logging/tests/main.cpp`
