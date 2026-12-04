/**
 * @file async_logger.cpp
 * @brief async_logger 实现。
 */
#include "origin/logging/loggers/async_logger.hpp"

#include <initializer_list>
#include <memory>
#include <string_view>
#include <vector>

#include "origin/logging/loggers/logger_base.hpp"
#include "origin/logging/sinks/sink.hpp"

#include "loggers/detail/async_logger_impl.hpp"
#include "task_pool.hpp"

namespace origin::logging {
using detail::AsyncLoggerImpl;

AsyncLogger::AsyncLogger(const std::string_view name, const std::shared_ptr<Sink>& sink)
    : LoggerBase(std::make_shared<AsyncLoggerImpl>(name, sink))
{
}

AsyncLogger::AsyncLogger(const std::string_view name,
                         const std::vector<std::shared_ptr<Sink>>& sinks)
    : LoggerBase(std::make_shared<AsyncLoggerImpl>(name, sinks.begin(), sinks.end()))
{
}

AsyncLogger::AsyncLogger(const std::string_view name,
                         const std::initializer_list<std::shared_ptr<Sink>>& sinks)
    : LoggerBase(std::make_shared<AsyncLoggerImpl>(name, sinks.begin(), sinks.end()))
{
}

AsyncLogger::AsyncLogger(const std::string_view name,
                         const std::shared_ptr<Sink>& sink,
                         const std::weak_ptr<TaskPool>& pool)
    : LoggerBase(std::make_shared<AsyncLoggerImpl>(name, sink, pool))
{
}

AsyncLogger::AsyncLogger(const std::string_view name,
                         const std::vector<std::shared_ptr<Sink>>& sinks,
                         const std::weak_ptr<TaskPool>& pool)
    : LoggerBase(std::make_shared<AsyncLoggerImpl>(name, sinks.begin(), sinks.end(), pool))
{
}

AsyncLogger::AsyncLogger(const std::string_view name,
                         const std::initializer_list<std::shared_ptr<Sink>>& sinks,
                         const std::weak_ptr<TaskPool>& pool)
    : LoggerBase(std::make_shared<AsyncLoggerImpl>(name, sinks.begin(), sinks.end(), pool))
{
}

}  // namespace origin::logging
