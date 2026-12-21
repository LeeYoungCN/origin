/**
 * @file async_logger.hpp
 * @brief 异步 logger。
 */
#ifndef ORIGIN_LOGGING_LOGGERS_ASYNC_LOGGER_HPP
#define ORIGIN_LOGGING_LOGGERS_ASYNC_LOGGER_HPP

#include <initializer_list>
#include <memory>
#include <string_view>
#include <vector>

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/loggers/logger_base.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
class TaskPool;

/**
 * @brief 异步 logger：把日志投递给 `TaskPool`，由 worker 线程写入 sink。
 *
 * `log()` 只把日志放入池的任务队列，返回时日志尚未写出；队列满时调用线程会阻塞。
 * 不传 pool 的重载使用 Registry 的 root task pool，因此必须先
 * `set_root_task_pool()`，否则构造失败。运行期池被销毁后，`log()` 会回退为同步写。
 *
 * @note `flush()` 是异步的（与 spdlog 异步 logger 语义一致）：只向队列投递 flush 任务
 * 后立即返回，不等待此前入队的日志写完。默认单 worker 按 FIFO 顺序执行；多 worker 时
 * flush 任务可能越过尚未执行的日志，`flush()` 返回不保证日志已落盘。需要同步保证时使用
 * 同步 logger，或保持单 worker；`shutdown()` 会排空队列并 join 工作线程
 */
class LOGGING_API AsyncLogger : public LoggerBase {
public:
    AsyncLogger() = delete;
    ~AsyncLogger() override = default;

    /**
     * @brief 用单个 sink 和 root task pool 构造。
     *
     * @param name logger 名称，不能为空
     * @param sink 目标 sink，不能为空
     * @note 名称/ sink 非法，或尚未设置 root task pool 时构造失败
     */
    AsyncLogger(std::string_view name, const std::shared_ptr<Sink>& sink);

    /**
     * @brief 用多个 sink 和 root task pool 构造。
     *
     * @param name logger 名称，不能为空
     * @param sinks 目标 sink 列表，不能为空或含空指针
     * @note 尚未设置 root task pool 时抛 `std::runtime_error`
     */
    AsyncLogger(std::string_view name, const std::vector<std::shared_ptr<Sink>>& sinks);

    /**
     * @brief 用初始化列表形式的多个 sink 和 root task pool 构造。
     *
     * @param name logger 名称，不能为空
     * @param sinks 目标 sink 列表，不能为空或含空指针
     * @note 尚未设置 root task pool 时抛 `std::runtime_error`
     */
    AsyncLogger(std::string_view name, const std::initializer_list<std::shared_ptr<Sink>>& sinks);

    /**
     * @brief 用单个 sink 和指定 task pool 构造。
     *
     * @param name logger 名称，不能为空
     * @param sink 目标 sink，不能为空
     * @param pool 执行写出的任务池；不能为空或已过期，否则抛 `std::invalid_argument`
     */
    AsyncLogger(std::string_view name,
                const std::shared_ptr<Sink>& sink,
                const std::weak_ptr<TaskPool>& pool);

    /**
     * @brief 用多个 sink 和指定 task pool 构造。
     *
     * @param name logger 名称，不能为空
     * @param sinks 目标 sink 列表，不能为空或含空指针
     * @param pool 执行写出的任务池；不能为空或已过期，否则抛 `std::invalid_argument`
     */
    AsyncLogger(std::string_view name,
                const std::vector<std::shared_ptr<Sink>>& sinks,
                const std::weak_ptr<TaskPool>& pool);

    /**
     * @brief 用初始化列表形式的多个 sink 和指定 task pool 构造。
     *
     * @param name logger 名称，不能为空
     * @param sinks 目标 sink 列表，不能为空或含空指针
     * @param pool 执行写出的任务池；不能为空或已过期，否则抛 `std::invalid_argument`
     */
    AsyncLogger(std::string_view name,
                const std::initializer_list<std::shared_ptr<Sink>>& sinks,
                const std::weak_ptr<TaskPool>& pool);
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_LOGGERS_ASYNC_LOGGER_HPP
