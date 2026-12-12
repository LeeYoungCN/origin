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

#include "origin/common/debug/debug_logger.h"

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
        ORIGIN_DEBUG_ERR("Create task pool failed. Capacity must be greater than zero.");
        throw std::invalid_argument("Capacity must be greater than zero.");
    }

    if (capacity > TASK_POOL_MAX_CAPACITY) {
        ORIGIN_DEBUG_ERR("Create task pool failed. Capacity out of range: {}. Max: {}.",
                         capacity,
                         TASK_POOL_MAX_CAPACITY);
        throw std::out_of_range("Capacity out of range.");
    }
    return capacity;
}

uint32_t validate_thread_cnt(const uint32_t threadCnt)
{
    if (threadCnt == 0) {
        ORIGIN_DEBUG_ERR("Create task pool failed. Thread count must be greater than zero.");
        throw std::invalid_argument("Thread count must be greater than zero.");
    }

    if (threadCnt > TASK_POOL_MAX_THREAD_CNT) {
        ORIGIN_DEBUG_ERR("Create task pool failed. Thread count out of range: {}. Max: {}.",
                         threadCnt,
                         TASK_POOL_MAX_THREAD_CNT);
        throw std::out_of_range("Thread count out of range.");
    }
    return threadCnt;
}
}  // namespace

TaskPool::TaskPool(const uint32_t capacity, const uint32_t threadCnt)
    : _buffer(validate_capacity(capacity)),
      _threadCnt(validate_thread_cnt(threadCnt)),
      _paramStr(std::format("Capacity: {}, Thread count: {}.", capacity, threadCnt))
{
    ORIGIN_DEBUG_DBG("Create task pool. {}", _paramStr);
    _threadPool.reserve(_threadCnt);
    start();
}

TaskPool::~TaskPool()
{
    shutdown();
    ORIGIN_DEBUG_DBG("Release task pool. {}", _paramStr);
}

void TaskPool::log(const std::shared_ptr<LoggerImplBase>& logger, const LogMsg& logMsg)
{
    _buffer.enqueue_wait(LogTask(TaskType::LOG, logger, logMsg));
}

void TaskPool::flush(const std::shared_ptr<LoggerImplBase>& logger)
{
    _buffer.enqueue_wait(LogTask(TaskType::FLUSH, logger, LogMsg()));
}

void TaskPool::start()
{
    for (uint32_t i = 0; i < _threadCnt; i++) {
        _threadPool.emplace_back(&TaskPool::worker_loop, this, i + 1);
    }

    ORIGIN_DEBUG_TRACE("Task pool start.");
}

void TaskPool::shutdown()
{
    if (_stopped.exchange(true, std::memory_order_acq_rel)) {
        return;
    }

    for (uint32_t i = 0; i < _threadPool.size(); i++) {
        _buffer.enqueue_wait(LogTask(TaskType::SHUTDOWN));
    }

    for (auto& t : _threadPool) {
        if (t.joinable()) {
            t.join();
        }
    }

    _threadPool.clear();

    ORIGIN_DEBUG_TRACE("Task pool shutdown.");
}

void TaskPool::worker_loop([[maybe_unused]] const uint32_t idx)
{
    ORIGIN_DEBUG_DBG("Log task pool worker loop start. [{}/{}]", idx, _threadCnt);
    bool isRunning = true;
    while (isRunning) {
        LogTask task;
        _buffer.dequeue_wait(task);

        switch (task.type) {
            case TaskType::LOG:
                task.logger->backend_log(task.logMsg);
                break;
            case TaskType::FLUSH:
                task.logger->backend_flush();
                break;
            case TaskType::SHUTDOWN:
            default:
                isRunning = false;
                break;
        }
    }
    ORIGIN_DEBUG_DBG("Log task pool worker loop shutdown. [{}/{}]", idx, _threadCnt);
}

std::string_view TaskPool::param_string()
{
    return _paramStr;
}
}  // namespace origin::logging
