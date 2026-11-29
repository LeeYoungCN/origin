# 2026-11-29 异步 logger flush 语义 审计

## 元信息

- 仓库：`origin`
- 基线：`c37a364`；工作区：ASan 流水线改造未提交（`.github/workflows/asan-validation.yml`、`docs/status.md`、`docs/testing.md`、`.dsh/skills/origin-build-verify/SKILL.md`）
- 范围：`src/libs/logging`（`TaskPool`、`AsyncLoggerImpl`）及其测试 `test_async_logger.cpp`
- 方法：CI 失败日志 + 源码阅读；未做本地复现
- 限制：只在 `asan/linux-gcc` job 观察到一次失败；未在 MSVC/MinGW 本地跑过 ASan；未确认其他平台是否会稳定复现

## 结论摘要

| 级别 | 数量 | 说明 |
|---|---:|---|
| P0 | 0 | |
| P1 | 1 | 多线程任务池下 `flush()` 不保证此前入队的日志已落地 |
| P2 | 0 | |

## 问题清单

| ID | 级别 | 状态 | 位置 | 问题 | 建议 |
|---|---|---|---|---|---|
| `LOGGING-015` | P1 | open | `src/libs/logging/src/internal/task_pool.cpp:52-55`、`87-109` | `flush()` 只把 FLUSH 任务排到队尾，3 个 worker 并发取任务时不保证前面的 LOG 已完成，造成尾部日志丢失 | 给 FLUSH 增加在途任务屏障（序号/计数），或把 flush 串行化并等待队列排空 |

## 详细说明

### `LOGGING-015` `flush()` 不等待在途 LOG 任务，尾部日志丢失

- 证据：2026-11-29 ASan 流水线 `asan/linux-gcc` job 失败，用例总耗时 5414 ms：

  ```text
  [2026-11-29 06:47:14.465][E][Tid: 3320][test_async_logger.cpp:80][wait_flush_complete]: Wait flush finish. Timeout: 5000, expected: 1200, disk: 1198, buffer: 2.
  /home/runner/work/origin/origin/src/libs/logging/tests/src/test_loggers/test_async_logger.cpp:85: Failure
  [  FAILED  ] TestAsyncLogger.log_function (5414 ms)
  ```

  等待满 5000 ms 后 `disk` 仍是 1198、`buffer` 仍是 2，说明最后 2 条日志是在 flush 执行之后才写进 sink 的，之后没有新的 flush，因此不会自行恢复——不是“跑得慢”。
- 机制：
  1. `AsyncLoggerImpl::flush_it()` 通过 `pool->flush(shared_from_this())` 投递 FLUSH 任务（`src/libs/logging/src/loggers/internal/async_logger_impl.cpp:59-67`）；
  2. `TaskPool::flush()` 只是 `_buffer.enqueue_wait(LogTask(TaskType::FLUSH, ...))`，没有任何屏障（`src/libs/logging/src/internal/task_pool.cpp:52-55`）；
  3. `TaskPool` 有 3 个 worker 从同一个队列并发 `dequeue_wait`（`task_pool.cpp:87-109`）。队列 FIFO 只保证 FLUSH 比其他任务晚**取出**，不保证这些任务已经**执行完成**；
  4. 于是最后一个/两个 LOG 任务与 FLUSH 任务被不同线程同时处理，FLUSH 先执行 `backend_flush()`，把当时的 1198 条刷盘，随后那 2 条才写入 sink buffer。
- 影响：对外语义是“调用 `flush()` 后此前日志都已落地”，实际并不成立。用户在 `flush()` 后立即退出进程（或 `std::exit`、崩溃处理路径）会丢最后几条日志；`BasicFileSink` 上表现为文件尾部缺行。Debug 非插桩构建下窗口只有几十微秒，通常靠时序碰巧通过，因此长期未被发现。
- 附带问题：失败用例的轮询只检查 `disk().size()`，不检查 `buffer()` 是否为空（`test_async_logger.cpp:73-88`），所以在“flush 提前执行”场景下只能靠超时报错，错误信息也容易让人误判为性能问题。
- 修复建议：
  - 给池内任务引入递增序号与完成计数；FLUSH 任务携带入队序号，执行前等待“完成数 ≥ 序号 - 1”，再调用 `backend_flush()`；
  - 或改为“在途任务计数 + 条件变量”：入队加一、完成后减一，FLUSH 等待在途计数归零后刷新；
  - 也可考虑把 flush 任务固定由单个 worker 串行处理并等待队列排空，但要与 `shutdown()` 的现有幂等逻辑一起处理，避免死锁（参见 `LOGGING-002`）。
- 验证方式（待修复后执行）：
  - 复现：ASan/Debug 下跑 `test_origin --gtest_filter=TestAsyncLogger.log_function`，或人为在 worker 处理 LOG 时插入延迟放大窗口；
  - 断言：用例结束时 `disk().size() == 1200` 且 `buffer().empty()`；
  - 回归：MSVC x64 Debug 与 MinGW Debug 全量 ctest 3/3，加 ASan 四平台。

## 设计决策

- 未做“只改测试规避”的决定：把 `log_function` 改成 flush 两次或用例内重试会掩盖库缺陷，因此记录为待修问题。

## 验证记录

```text
CI asan/linux-gcc（2026-11-29）
TestAsyncLogger.log_function: FAILED (5414 ms), disk 1198 / buffer 2 / expected 1200
本地未复现（未启用 ASan，未运行）
```

## 后续

- 修复后把 `LOGGING-015` 置为 `fixed`，补 `fixed_in` 与验证命令结果；若只加屏障未覆盖所有 flush 路径，标 `partial` 并写明缺口。
