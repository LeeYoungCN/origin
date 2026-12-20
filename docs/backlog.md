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
| P2 | Utils 已有接口适配 `path_to_utf8` / `utf8_to_path` | [#6](https://github.com/LeeYoungCN/origin/issues/6) | `get_file_modify_time` 已统一走 `utf8_to_path`（Windows 不再重复 UTF-8→UTF-16 转换，POSIX 改用 `error_code` 重载）；剩余 `get_file_info` 直接 `fs::file_size(path, ec)`，测试中仍有 `temp_directory_path().string()` 与 `to_filesystem_path`；统一改用 `utf8_to_path` / `path_to_utf8`，补充非 ASCII 与非法 UTF-8 用例。 |
| P2 | Logging 文件 sink 通过 `list_directory` 适配 UTF-8 路径 | [#15](https://github.com/LeeYoungCN/origin/issues/15) | daily/rotating sink 的 `init_file_queue()` 直接使用 `directory_iterator(_directory)` 与 `.string()`；新增公共 `list_directory` 接口，内部完成 UTF-8 ↔ 原生路径转换，补充非 ASCII 路径测试。 |
| P2 | 补充 `FileWriter` 并发回归测试 | [#7](https://github.com/LeeYoungCN/origin/issues/7) | #2 的锁修复暂无多线程用例，需覆盖 `write` / `write_line` / `flush` / `size` / `close` / `reopen` 的并发调用。 |
| P2 | 优化文件读写接口命名与错误码颗粒度 | [#11](https://github.com/LeeYoungCN/origin/issues/11) | 评估 `write_text_file` / `write_binary_file` / `read_binary_file` / `read_text_file` 的命名与默认参数一致性；读取失败当前固定为 `ERR_UTILS_IO_ERROR`，需与写路径统一按 `errno` 映射，并明确公共 API 兼容策略。 |
| P3 | 评估拆分文件读写实现 | [#12](https://github.com/LeeYoungCN/origin/issues/12) | `file.cpp` 中的 `write_file_impl`、`read_file_impl` 及四个公开读写入口较集中；评估是否拆到独立 `.cpp`，先看复杂度与收益，避免无必要拆分。 |
| P3 | 清理 `FileWriterImpl` 的 `throw_file_writer_error` | [#13](https://github.com/LeeYoungCN/origin/issues/13) | 匿名命名空间辅助函数固定日志/消息为 “Open file failed”，却被路径非法、目标非文件、创建目录失败等场景复用；错误分类、日志和异常消息拼接集中在一个函数。建议改为传入操作上下文/错误类别，统一消息和异常映射，保持现有对外异常类型与约定文本。 |
| P3 | 重构 filesystem 路径接口，避免重复转换 | [#14](https://github.com/LeeYoungCN/origin/issues/14) | `FileWriterImpl` 及 filesystem 公共接口大量接收 `std::string_view`，同一条路径在 `make_absolute_path`、`utf8_to_path`、`get_entry_type`、`create_directory`、`get_file_size` 等调用中重复校验/转换；需评估模块结构，提取以 `std::filesystem::path` 为入参的模块内公共函数，同时保持公共 API 的 UTF-8 边界。 |

## 相关文件

- `src/libs/utils/include/origin/filesystem/filesystem.h`
- `src/libs/utils/include/origin/filesystem/file_writer.h`
- `src/libs/utils/src/filesystem/detail/file_writer_impl.cpp`
- `src/libs/utils/src/filesystem/file.cpp`
- `src/libs/utils/src/filesystem/detail/path_encoding.hpp`
- `src/libs/logging/src/sinks/detail/rotating_file_sink_impl.cpp`
- `src/libs/logging/src/sinks/detail/daily_file_sink_impl.cpp`
- `src/libs/utils/tests/src/test_filesystem/file/test_file_*.cpp`
- `src/libs/utils/tests/src/test_filesystem/entry_type/test_entry_type.cpp`
- `src/libs/utils/tests/src/test_error_code_api.cpp`
