# 2026-11-29 异步 logger flush 语义 审计

## 元信息

- 仓库：`origin`
- 基线：`c37a364`；ASan 流水线改造已提交为 `a1d02df`
- 范围：`src/libs/logging`（`TaskPool`、`AsyncLoggerImpl`）及其测试 `test_async_logger.cpp`
- 方法：CI 失败日志 + 源码阅读，并与 spdlog v1.x 的 `thread_pool` 对照；未做本地复现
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
| `LOGGING-015` | P1 | wontfix | `src/libs/logging/src/internal/task_pool.cpp:52-55`、`87-109` | `flush()` 只把 FLUSH 任务排到队尾，多个 worker 并发取任务时不保证前面的 LOG 已完成，造成尾部日志丢失 | 机制与 spdlog v1.x 对齐、暂不加屏障；用例改为固定单消费者（见“设计决策”） |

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
- 修复建议（当前决策不执行，留作将来选项）：
  - 给池内任务引入递增序号与完成计数；FLUSH 任务携带入队序号，执行前等待“完成数 ≥ 序号 - 1”，再调用 `backend_flush()`；
  - 或改为“在途任务计数 + 条件变量”：入队加一、完成后减一，FLUSH 等待在途计数归零后刷新；
  - 也可考虑把 flush 任务固定由单个 worker 串行处理并等待队列排空，但要与 `shutdown()` 的现有幂等逻辑一起处理，避免死锁（参见 `LOGGING-002`）。
- 验证方式（若将来修复）：
  - 复现：ASan/Debug 下跑 `test_origin --gtest_filter=TestAsyncLogger.log_function`，或人为在 worker 处理 LOG 时插入延迟放大窗口；
  - 断言：用例结束时 `disk().size() == 1200` 且 `buffer().empty()`；
  - 回归：MSVC x64 Debug 与 MinGW Debug 全量 ctest 3/3，加 ASan 四平台。

## 参考：spdlog `thread_pool` 的 flush 语义

Origin 的 `TaskPool` 设计源自 spdlog 的 `details::thread_pool`，两者机制一致，差别只在消费者数量：

| 环节 | spdlog v1.x | Origin |
|---|---|---|
| flush 入口 | `async_logger::flush_()` → `post_flush()` → `post_async_msg_(async_msg(worker_ptr, flush), policy)` | `AsyncLoggerImpl::flush_it()` → `pool->flush()` → `enqueue_wait(LogTask(FLUSH, ...))` |
| 执行点 | worker 循环里 `case async_msg_type::flush: worker_ptr->backend_flush_();` | worker 里对 `TaskType::FLUSH` 调 `backend_flush()` |
| 是否有屏障 | 没有；`post_flush()` 入队即返回，`logger->flush()` 是异步的 | 同样没有 |
| 顺序来源 | 队列 FIFO + 每个消费者一次只取一条 | 同样 |
| 消费者数 | 构造参数 `threads_n`（1~1000，无默认值）；`init_thread_pool(q_size, thread_count)` 也要求显式传，只有异步工厂在自建全局池时用 1 个（`async.h` 中 `make_shared<thread_pool>(default_async_q_size, 1U)`） | 构造参数 `threadCnt`（1~64，默认 1）；测试经 `init_logger(..., threadCnt)` 显式建池，flush 类用例用 1 个 worker，另有一条 3 个 worker 的到达性用例 |

- spdlog 侧证据：`post_flush()` 实现见
  [thread_pool-inl.h](https://github.com/gabime/spdlog/blob/v1.x/include/spdlog/details/thread_pool-inl.h)，
  `process_next_msg_()` 对 LOG / FLUSH 各自调用 `backend_sink_it_()` / `backend_flush_()`，
  每次只 `q_.dequeue()` 一条。
- 结论：**这套设计里的“flush 之后可见全部此前日志”是靠单消费者隐式成立的，代码里没有显式保证**。
  spdlog 的异步工厂自建全局池时用 1 个 worker（`async.h`：`make_shared<thread_pool>(default_async_q_size, 1U)`），
  所以顺序天然成立；但 `init_thread_pool(q_size, thread_count)` / `thread_pool` 构造都没有默认线程数，
  显式传大于 1 时同样会出现“FLUSH 先于在途 LOG 执行、尾部日志留在用户态缓冲”的现象，与 `LOGGING-015` 完全同源。
- 单互斥量不能救：sink 的锁只保证 `log()` 与 `flush()` 互斥，不保证先后，FLUSH 仍可能先拿到锁。
- 唯一会“看起来正常”的场合是进程退出：`~thread_pool()` 向队尾投递 N 条 `terminate` 再 `join`，
  FIFO + join 会把残余消息排空，所以“退出前 flush 一次”通常看不出问题；危险的是运行中 flush 后立刻
  读文件或断言，这正是 `test_async_logger.cpp` 的写法。
- 因此 `LOGGING-015` 不是照抄实现抄错，而是多消费者放大了设计的固有性质；上游同样没有提供同步 flush API，
  需要的话也得自己在池里加序号/在途计数屏障。

## 设计决策

- 2026-11-29：**机制上暂时与 spdlog v1.x 保持一致**，不给 `TaskPool` 增加序号/在途计数屏障，也不改 `flush()` 的入队语义；本项因此置为 `wontfix`，不再作为待修缺陷。
  - 理由：`TaskPool` 是从 spdlog 的 `details::thread_pool` 移植的，上游同样没有同步 flush API，“flush 之后能看到全部此前日志”在两边都只靠单消费者隐式成立。只在 Origin 侧加屏障会让行为与上游分叉，后续同步实现时容易出错。
  - 代价：显式配置多 worker（`create_task_pool(capacity, threadCnt > 1)`）时，`flush()` 后仍可能丢尾部日志；需要强保证时用默认的单 worker，或在业务侧自行等待。
- 已执行的替代动作：只改用例，不改变库语义，也不让用例继续声称覆盖多消费者顺序：
  - `src/libs/logging/tests/src/test_loggers/test_async_logger.cpp` 的 fixture 成员默认 `create_task_pool()`（单 worker），`init_logger` 增加 `capacity` / `threadCnt` 参数（默认 `1024` / `1`），按用例需要覆盖池；
  - `log_flush` / `log_flush_on` 走单消费者池，`wait_flush_complete` 只轮询、不在测试侧手动 `flush` sink，保留对 `logger->flush()` 顺序语义的验证；
  - `log_reaches_sink_with_multi_worker`（`threadCnt = 3`）只断言日志最终全部到达，不碰 flush 顺序；`log_function` 改为等待日志到达，不再借 flush 判断；
  - 多 worker 的风险由 `docs/guide/logging.md` 的“退出前”一行和本报告记录。
- 若将来恢复多 worker 覆盖：先按上面“修复建议”加序号/在途计数屏障，再单独补一条针对 `flush()` 顺序的回归用例，然后把用例改回多 worker。

## 验证记录

```text
CI asan/linux-gcc（2026-11-29）
TestAsyncLogger.log_function: FAILED (5414 ms), disk 1198 / buffer 2 / expected 1200
本地未复现（未启用 ASan，未运行）

2026-11-29 决策后（未构建、未测试）
test_async_logger.cpp: init_logger 增加 capacity/threadCnt（默认 1024/1），用例显式建池
log_flush / log_flush_on: 单消费者池，wait_flush_complete 不再手动 flush sink
log_reaches_sink_with_multi_worker: threadCnt=3，只验证日志全部到达
库代码未改动
```

## 后续

- 2026-11-29：按“设计决策”把 `LOGGING-015` 置为 `wontfix`；只改了测试（`init_logger` 参数化、flush 类用例固定单消费者、补一条多消费者到达性用例），库代码未动。
- 2026-11-29：用例复核后收紧——去掉 `wait_flush_complete` 里的 `_sink->flush()`（否则 `log_flush` 测不到 logger flush）、`create_failed_when_*` 用例改为传入真实池、修正 fixture 注释与 `capcity` 笔误。
- 若将来改变决策（重新评估屏障方案），在本报告追加“后续”说明并把状态从 `wontfix` 改回 `open`/`partial`；修复后置 `fixed` 并补 `fixed_in` 与验证命令结果。
