/**
 * @file task_pool.cpp
 * @brief task_pool 实现。
 */
#include "task_pool.hpp"

#include <atomic>
#include <cstdint>
#include <format>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/container/concurrent_blocking_queue.hpp"

#include "origin/logging/detail/constants.h"
#include "origin/logging/log_msg.hpp"

#include "detail/log_task.hpp"
#include "loggers/detail/logger_impl_base.hpp"

namespace origin::logging {
using namespace origin::container;
using detail::LoggerImplBase;
using detail::LogTask;
using detail::TaskType;

namespace {
// 队列槽位按 capacity 预分配，这里把上限与实际内存预算绑定，避免误传巨大值。
// 预算只约束“上限能有多大”，不约束实际创建的容量。
static_assert(TASK_POOL_MAX_CAPACITY * sizeof(std::optional<LogTask>) <=
                  TASK_POOL_MAX_QUEUE_MEMORY_BUDGET,
              "TaskPool max capacity exceeds the queue memory budget.");

uint32_t validate_capacity(const uint32_t capacity)
{
    if (capacity == 0) {
        ORIGIN_DEBUG_ERROR("Create task pool failed. Capacity must be greater than zero.");
        throw std::invalid_argument("Capacity must be greater than zero.");
    }

    if (capacity > TASK_POOL_MAX_CAPACITY) {
        ORIGIN_DEBUG_ERROR("Create task pool failed. Capacity out of range: {}. Max: {}.",
                           capacity,
                           TASK_POOL_MAX_CAPACITY);
        throw std::out_of_range("Capacity out of range.");
    }
    return capacity;
}

uint32_t validate_thread_cnt(const uint32_t thread_cnt)
{
    if (thread_cnt == 0) {
        ORIGIN_DEBUG_ERROR("Create task pool failed. Thread count must be greater than zero.");
        throw std::invalid_argument("Thread count must be greater than zero.");
    }

    if (thread_cnt > TASK_POOL_MAX_THREAD_CNT) {
        ORIGIN_DEBUG_ERROR("Create task pool failed. Thread count out of range: {}. Max: {}.",
                           thread_cnt,
                           TASK_POOL_MAX_THREAD_CNT);
        throw std::out_of_range("Thread count out of range.");
    }
    return thread_cnt;
}
}  // namespace

TaskPool::TaskPool(const uint32_t capacity, const uint32_t thread_cnt)
    : buffer_(validate_capacity(capacity)),
      thread_cnt_(validate_thread_cnt(thread_cnt)),
      param_str_(std::format("Capacity: {}, Thread count: {}.", capacity, thread_cnt))
{
    ORIGIN_DEBUG_DBG("Create task pool. {}", param_str_);
    thread_pool_.reserve(thread_cnt_);
    start();
}

TaskPool::~TaskPool()
{
    shutdown();
    ORIGIN_DEBUG_DBG("Release task pool. {}", param_str_);
}

void TaskPool::log(const std::shared_ptr<LoggerImplBase>& logger, const LogMsg& log_msg)
{
    buffer_.enqueue_wait(LogTask(TaskType::Log, logger, log_msg));
}

void TaskPool::flush(const std::shared_ptr<LoggerImplBase>& logger)
{
    buffer_.enqueue_wait(LogTask(TaskType::Flush, logger, LogMsg()));
}

void TaskPool::start()
{
    for (uint32_t i = 0; i < thread_cnt_; i++) {
        thread_pool_.emplace_back(&TaskPool::worker_loop, this, i + 1);
    }

    ORIGIN_DEBUG_TRACE("Task pool start.");
}

void TaskPool::shutdown()
{
    if (stopped_.exchange(true, std::memory_order_acq_rel)) {
        return;
    }

    for (uint32_t i = 0; i < thread_pool_.size(); i++) {
        buffer_.enqueue_wait(LogTask(TaskType::Shutdown));
    }

    for (auto& t : thread_pool_) {
        if (t.joinable()) {
            t.join();
        }
    }

    thread_pool_.clear();

    ORIGIN_DEBUG_TRACE("Task pool shutdown.");
}

void TaskPool::worker_loop([[maybe_unused]] const uint32_t idx)
{
    ORIGIN_DEBUG_DBG("Log task pool worker loop start. [{}/{}]", idx, thread_cnt_);
    bool is_running = true;
    while (is_running) {
        LogTask task;
        buffer_.dequeue_wait(task);

        switch (task.type) {
            case TaskType::Log:
                task.logger->backend_log(task.log_msg);
                break;
            case TaskType::Flush:
                task.logger->backend_flush();
                break;
            case TaskType::Shutdown:
            default:
                is_running = false;
                break;
        }
    }
    ORIGIN_DEBUG_DBG("Log task pool worker loop shutdown. [{}/{}]", idx, thread_cnt_);
}

std::string_view TaskPool::param_string()
{
    return param_str_;
}
}  // namespace origin::logging
