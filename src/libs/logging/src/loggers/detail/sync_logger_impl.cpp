/**
 * @file sync_logger_impl.cpp
 * @brief sync_logger_impl 实现。
 */
#include "loggers/detail/sync_logger_impl.hpp"

#include <memory>
#include <string_view>

#include "origin/logging/sinks/sink.hpp"

#include "loggers/detail/logger_impl_base.hpp"

namespace origin::logging::detail {

SyncLoggerImpl::SyncLoggerImpl(const std::string_view name, const std::shared_ptr<Sink>& sink)
    : LoggerImplBase(name, sink)
{
}

void SyncLoggerImpl::log_it(const LogMsg& log_msg)
{
    backend_log(log_msg);
}

void SyncLoggerImpl::flush_it()
{
    backend_flush();
}
}  // namespace origin::logging::detail
