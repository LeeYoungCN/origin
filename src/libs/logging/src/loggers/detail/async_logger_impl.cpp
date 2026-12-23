/**
 * @file async_logger_impl.cpp
 * @brief async_logger_impl 实现。
 */
#include "loggers/detail/async_logger_impl.hpp"

#include <memory>
#include <stdexcept>
#include <string_view>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/log_msg.hpp"
#include "origin/logging/sinks/sink.hpp"

#include "detail/registry.hpp"
#include "loggers/detail/logger_impl_base.hpp"
#include "task_pool.hpp"

namespace origin::logging::detail {

AsyncLoggerImpl::AsyncLoggerImpl(const std::string_view name, const std::shared_ptr<Sink>& sink)
    : LoggerImplBase(name, sink), task_pool_(REGISTRY.root_task_pool())
{
    throw_if_task_pool_invalid(true);
}

AsyncLoggerImpl::AsyncLoggerImpl(const std::string_view name,
                                 const std::shared_ptr<Sink>& sink,
                                 const std::weak_ptr<TaskPool>& pool)
    : LoggerImplBase(name, sink), task_pool_(pool)
{
    throw_if_task_pool_invalid(false);
}

void AsyncLoggerImpl::throw_if_task_pool_invalid(const bool use_root)
{
    if (task_pool_.expired()) {
        if (use_root) {
            constexpr const char* kErrorInfo =
                "Async logger requires a task pool to be registered in the registry.";
            ORIGIN_DEBUG_ERROR("Create logger failed. Name: {}. {}", name_, kErrorInfo);
            throw std::runtime_error(kErrorInfo);
        } else {
            constexpr const char* kErrorInfo = "Task pool cannot be nullptr.";
            ORIGIN_DEBUG_ERROR("Create logger failed. Name: {}. {}", name_, kErrorInfo);
            throw std::invalid_argument(kErrorInfo);
        }
    }
}

void AsyncLoggerImpl::log_it(const LogMsg& log_msg)
{
    auto pool = task_pool_.lock();
    if (!pool) {
        ORIGIN_DEBUG_ERROR("Async logger task pool expired, fallback to sync. logger: {}.", name_);
        backend_log(log_msg);
        return;
    }
    pool->log(shared_from_this(), log_msg);
}

void AsyncLoggerImpl::flush_it()
{
    auto pool = task_pool_.lock();
    if (!pool) {
        backend_flush();
        return;
    }
    pool->flush(shared_from_this());
}
}  // namespace origin::logging::detail
