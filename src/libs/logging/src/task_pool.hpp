/**
 * @file task_pool.hpp
 * @brief task_pool 声明。
 */

#ifndef ORIGIN_LOGGING_TASK_POOL_HPP
#define ORIGIN_LOGGING_TASK_POOL_HPP
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "origin/container/concurrent_blocking_queue.hpp"

#include "origin/logging/log_msg.hpp"

#include "detail/log_task.hpp"

namespace origin::logging {

namespace detail {
class LoggerImplBase;
}  // namespace detail

// TaskPool 是公共 API 类型，命名空间和实现文件都在 origin::logging 外层；
// 定义不放进安装头，调用方只通过 create_task_pool() 等接口拿到 shared_ptr。
class TaskPool {
public:
    TaskPool() = delete;
    ~TaskPool();
    TaskPool(uint32_t capacity, uint32_t thread_cnt);

    void log(const std::shared_ptr<detail::LoggerImplBase>& logger, const LogMsg& log_msg);
    void flush(const std::shared_ptr<detail::LoggerImplBase>& logger);
    std::string_view param_string();

private:
    void start();
    void shutdown();
    void worker_loop(uint32_t idx);

private:
    container::ConcurrentBlockingQueue<detail::LogTask> buffer_;
    uint32_t thread_cnt_{0};
    std::vector<std::thread> thread_pool_;
    std::string param_str_;
    std::atomic<bool> stopped_{false};
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_TASK_POOL_HPP
