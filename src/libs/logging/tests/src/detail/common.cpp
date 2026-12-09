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

#include "origin/common/debug/debug_logger.h"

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
    auto mockSink = new MockSinkSt(std::move(sink));
    return reinterpret_cast<SinkSt*>(mockSink);
}

void destroy_mock_sink_st(SinkSt* sink)
{
    if (sink == nullptr) {
        return;
    }

    auto mockSink = reinterpret_cast<MockSinkSt*>(sink);

    if (mockSink->ptr != nullptr) {
        ORIGIN_DEBUG_DBG("Release MockSinkSt. UseCnt: {}. {}.",
                         mockSink->ptr.use_count(),
                         mockSink->ptr->param_string());
        mockSink->ptr.reset();
    }
    delete mockSink;
}

LoggerSt* create_mock_logger_st(std::shared_ptr<origin::logging::Logger> logger)
{
    auto mockLogger = new MockLoggerSt(std::move(logger));
    return reinterpret_cast<LoggerSt*>(mockLogger);
}

void destroy_mock_logger_st(LoggerSt* logger)
{
    if (logger == nullptr) {
        return;
    }

    const auto mockLogger = reinterpret_cast<MockLoggerSt*>(logger);

    if (mockLogger->ptr != nullptr) {
        ORIGIN_DEBUG_DBG("Release MockLoggerSt. UseCnt: {}. Name: {}.",
                         mockLogger->ptr.use_count(),
                         mockLogger->ptr->name());
        mockLogger->ptr.reset();
    }
    delete mockLogger;
}

FormatterSt* create_mock_formatter_st(std::unique_ptr<origin::logging::Formatter> formatter)
{
    const auto mockLogger = new MockFormatterSt(std::move(formatter));
    return reinterpret_cast<FormatterSt*>(mockLogger);
}
void destroy_mock_formatter_st(FormatterSt* formatter)
{
    if (formatter == nullptr) {
        return;
    }

    const auto mockFormatter = reinterpret_cast<MockFormatterSt*>(formatter);

    if (mockFormatter->ptr != nullptr) {
        ORIGIN_DEBUG_DBG("Release MockFormatterSt.");
        mockFormatter->ptr.reset();
    }
    delete mockFormatter;
}

TaskPoolSt* create_mock_task_pool_st(std::shared_ptr<origin::logging::TaskPool> taskPool)
{
    const auto mockLogger = new MockTaskPoolSt(std::move(taskPool));
    return reinterpret_cast<TaskPoolSt*>(mockLogger);
}
void destroy_mock_task_pool_st(TaskPoolSt* taskPool)
{
    if (taskPool == nullptr) {
        return;
    }

    const auto mockTaskPool = reinterpret_cast<MockTaskPoolSt*>(taskPool);

    if (mockTaskPool->ptr != nullptr) {
        ORIGIN_DEBUG_DBG("Release MockFormatterSt.");
        mockTaskPool->ptr.reset();
    }
    delete mockTaskPool;
}

}  // namespace logging_test
