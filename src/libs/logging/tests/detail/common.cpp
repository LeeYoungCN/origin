/**
 * @file common.cpp
 * @brief common 测试。
 */
#include "detail/common.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <format>
#include <memory>
#include <string>
#include <utility>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/filesystem/filesystem.h"
#include "origin/process/process.h"

#include "origin/logging/c/logging_c.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace logging_test {
using namespace origin;
using namespace origin::logging;

int32_t diff_log_level(LogLevel a, LogLevel b)
{
    return static_cast<int32_t>(a) - static_cast<int32_t>(b);
}

std::string get_logger_name(const testing::TestInfo* test_info)
{
    return std::format("{}.{}", test_info->test_suite_name(), test_info->name());
}

std::string get_log_dir()
{
    return filesystem::join_paths({process::get_executable_directory(),
                                   "logs_" + std::to_string(process::get_curr_proc_id())});
}

SinkSt* create_mock_sink_st(std::shared_ptr<origin::logging::Sink> sink)
{
    auto mock_sink = new MockSinkSt(std::move(sink));
    return reinterpret_cast<SinkSt*>(mock_sink);
}

void destroy_mock_sink_st(SinkSt* sink)
{
    if (sink == nullptr) {
        return;
    }

    auto mock_sink = reinterpret_cast<MockSinkSt*>(sink);

    if (mock_sink->ptr != nullptr) {
        ORIGIN_DEBUG_DBG("Release MockSinkSt. UseCnt: {}. {}.",
                         mock_sink->ptr.use_count(),
                         mock_sink->ptr->param_string());
        mock_sink->ptr.reset();
    }
    delete mock_sink;
}

LoggerSt* create_mock_logger_st(std::shared_ptr<origin::logging::Logger> logger)
{
    auto mock_logger = new MockLoggerSt(std::move(logger));
    return reinterpret_cast<LoggerSt*>(mock_logger);
}

void destroy_mock_logger_st(LoggerSt* logger)
{
    if (logger == nullptr) {
        return;
    }

    const auto mock_logger = reinterpret_cast<MockLoggerSt*>(logger);

    if (mock_logger->ptr != nullptr) {
        ORIGIN_DEBUG_DBG("Release MockLoggerSt. UseCnt: {}. Name: {}.",
                         mock_logger->ptr.use_count(),
                         mock_logger->ptr->name());
        mock_logger->ptr.reset();
    }
    delete mock_logger;
}

FormatterSt* create_mock_formatter_st(std::unique_ptr<origin::logging::Formatter> formatter)
{
    const auto mock_logger = new MockFormatterSt(std::move(formatter));
    return reinterpret_cast<FormatterSt*>(mock_logger);
}
void destroy_mock_formatter_st(FormatterSt* formatter)
{
    if (formatter == nullptr) {
        return;
    }

    const auto mock_formatter = reinterpret_cast<MockFormatterSt*>(formatter);

    if (mock_formatter->ptr != nullptr) {
        ORIGIN_DEBUG_DBG("Release MockFormatterSt.");
        mock_formatter->ptr.reset();
    }
    delete mock_formatter;
}

TaskPoolSt* create_mock_task_pool_st(std::shared_ptr<origin::logging::TaskPool> task_pool)
{
    const auto mock_logger = new MockTaskPoolSt(std::move(task_pool));
    return reinterpret_cast<TaskPoolSt*>(mock_logger);
}
void destroy_mock_task_pool_st(TaskPoolSt* task_pool)
{
    if (task_pool == nullptr) {
        return;
    }

    const auto mock_task_pool = reinterpret_cast<MockTaskPoolSt*>(task_pool);

    if (mock_task_pool->ptr != nullptr) {
        ORIGIN_DEBUG_DBG("Release MockFormatterSt.");
        mock_task_pool->ptr.reset();
    }
    delete mock_task_pool;
}

}  // namespace logging_test
