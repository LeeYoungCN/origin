# Origin 状态快照

> 这是**人工维护**的快照，不是实时状态。事实来源优先级：
> [findings.json](audit/findings.json) > 审计报告 > 本文 > 其它文档。
> 行号会随提交漂移，修复前以符号和源码为准。

## 1. 当前快照

| 项 | 值 |
|---|---|
| 快照日期 | 2026-11-26 |
| 分支 / 修复提交 | `master` / `db4db92`（审计基线仍为 `c37a364`） |
| 工作区 | 干净（本批次已提交 `db4db92`） |
| 版本 | `2.0.0`，未发布；已有 tag `v1.0.0`、`v1.0.1` |
| 审计基线 | `c37a364`（2026-11-22 全量审计）；当前 53 项 = 0 open / 0 partial / 53 fixed |
| 许可证 | 仓库暂无 `LICENSE`，对外分发前必须补 |

审计计数、证据和验证方式以 [audit/README.md](audit/README.md) 与 [findings.json](audit/findings.json) 为准，本文不重复统计表。

## 2. 版本与发布状态

- 版本唯一来源：根 `CMakeLists.txt` 的 `ORIGIN_VERSION_FILE`（当前 `2.0.0`）。
- 当前 HEAD 不等于 `v2.0.0` tag，构建会得到 `2.0.0-dev+g<sha>[-dirty]`；完整串只进 `build_info.h`。
- 发布条件：改版本号 → 更新 `CHANGELOG.md` → 打 `v2.0.0` tag，且 CI 校验 tag 与版本一致。
- `ORIGIN_VERSION` 的 `-D` 覆盖会留在 CMake cache，换版本前用 `-UORIGIN_VERSION` 清除。

## 3. 构建与测试健康

本快照对应的工作区已跑过 MSVC x64 Debug 与 MinGW Debug 的构建与 ctest。

- 常规验证矩阵：MSVC x64 Debug + MinGW Debug；平台相关改动再补 Linux/macOS。
- 2026-11-25 修复：MSVC x64 Debug 与 MinGW Debug 的 configure/build/install 均通过，`ctest` 均 3/3（`test_Container` 30、`test_Utils` 146、`test_Logging` 231）。
- 2026-11-26 收口：`test_Utils` 增至 150；MSVC 与 MinGW 全量 `ctest` 均 3/3（`test_Logging` 231）。
- ctest 注册 `test_Common`、`test_Container`、`test_Utils`、`test_Logging`；聚合进程 `test_origin` 会构建但**不在 ctest 中**。
- `cmake --build --preset=*_build` 会连带 install；CI 的 `cmake-multi-cmake-presets.yml` 覆盖 6 个配置，`clang-tidy.yml` 不阻塞合并，`asan-validation.yml` 是 Debug + ASan 验证（Linux gcc/clang、macOS clang、Windows MSVC x64，含聚合 `test_origin`），Release 由 preset 流水线覆盖，这里不重复。

测试目标、补测位置和 CI 详情见 [testing.md](testing.md)。

## 4. 审计状态

当前没有仍 open / partial 的 P0。本次修复关闭了 5 条 P0：

| ID | 原问题 | 处理 |
|---|---|---|
| COMMON-001 | Linux `readlink` 失败写 `path[-1]` | 随调试接口 `working_env` 整体删除 |
| CONTAINER-001 | `BlockingQueue` 预构造后 placement new | 改用 `optional` 槽位，按需构造/析构 |
| CONTAINER-002 | `dequeue` 不检查 `try_lock` | 改为阻塞锁 + 出队通知 |
| CONTAINER-003 | `CString` 格式化截断后长度越界 | 随 `CString` 整体删除 |
| LOGGING-003 | `root_logger_raw()` 裸指针 UAF | 删除该公共 API |

证据和逐项状态见 [findings.json](audit/findings.json) 与 [audit/README.md](audit/README.md)。P1 与剩余清单不再在本文展开。

2026-11-25 后续（提交 `f0ad8af`）：`LOGGING-004` 的 C API 非法等级入口已改为校验后返回，不再让异常穿出；
`LOGGING-005` 的 sink 失败改用强制调试日志上报，并检查 `FileWriter` / 流的写入与刷新结果。
审计计数变为 34 open / 0 partial / 20 fixed。

2026-11-25 后续（提交 `b5e02e0`）：关闭 `COMMON-010`、`CROSS-001`、`CONTAINER-006`、
`UTILS-004`~`009`、`LOGGING-013`。`common`/`logging` 的 `extern "C"` 入口统一加异常保护；
`get_entry_type` 改用 `symlink_status` 并分开 FIFO/SOCKET；路径辅助不再抛异常；
`ErrorCode` 接口补 `[[nodiscard]]`；新增 `get_now_date_time(DateTimeSt&)`；
并发队列 `at/operator[]` 改为持锁返回拷贝。审计计数变为 24 open / 0 partial / 30 fixed。

2026-11-25 后续（P2 批次，提交 `5806cf7`）：关闭 `UTILS-010/011/014/016`、`LOGGING-008/009/010/014`、
`CONTAINER-011`、`CROSS-002`；`LOGGING-012` 因缺少真实 I/O 失败注入标 `partial`。
审计计数变为 13 open / 1 partial / 40 fixed。

2026-11-26 后续（提交 `db4db92`）：关闭 `COMMON-004/005/006/007/008/009/011/012`、`CROSS-003`、
`UTILS-012/013/015`、`LOGGING-011`。公共宏层集中到 `compiler.h`；`MAKE_ERROR` 增加字段掩码；
`get_executable_path` 的 Windows 分支改用宽字符 API；`is_path_too_long` 按 UTF-16 码元判断；
UTF-8 转 UTF-16 失败返回 `ERR_UTILS_PATH_INVALID`。审计计数变为 0 open / 1 partial / 53 fixed。

2026-12-21 后续：`LOGGING-012` 剩余的 I/O 失败注入缺口转入 GitHub issue #21 跟踪，从审计移除；审计计数变为 0 open / 0 partial / 53 fixed，审计报告目录已清空。

## 5. 文档偏差记录

已修正项见 git 历史，不再逐条维护。仍待处理（低优先级）：

- `script/deploy_origin.sh`、`script/check_clang.sh`、`script/refresh_def_str.sh` 没有文档入口。
- C API `origin_create_rotating_file_sink` 实际构造 `DailyFileSink` 的问题已在 guide 标注为已知缺陷，代码未修。
- `test_origin` 作为聚合入口仍无 `add_test`，是否注册需要单独决策（会影响 ctest 时长和失败定位）。

## 6. 维护方式

- 发版、审计基线更新、P0 修复后更新本文的“快照”和 P0 表；不要在此抄审计统计。
- 不要手工修改 `findings.json` 里的状态来“让文档一致”；先改代码和验证，再改状态。
- 修复 finding 时用 `id` + 符号定位，不要只按本文行号改。
