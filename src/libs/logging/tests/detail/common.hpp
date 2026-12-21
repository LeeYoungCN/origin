/**
 * @file common.hpp
 * @brief common 测试。
 */
#ifndef TEST_LOGGING_DETAIL_COMMON_H
#define TEST_LOGGING_DETAIL_COMMON_H

#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "origin/logging/c/logging_c.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
class TaskPool;
}

constexpr auto kInvalidLevelC = static_cast<LogLevelC>(LOG_LEVEL_C_OFF + 1);

struct MockLoggerSt {
    std::shared_ptr<origin::logging::Logger> ptr;
    MockLoggerSt() = default;
    explicit MockLoggerSt(std::shared_ptr<origin::logging::Logger> ptr) : ptr(std::move(ptr)) {}
};

struct MockSinkSt {
    std::shared_ptr<origin::logging::Sink> ptr;
    MockSinkSt() = default;
    explicit MockSinkSt(std::shared_ptr<origin::logging::Sink> ptr) : ptr(std::move(ptr)) {}
};

struct MockFormatterSt {
    std::unique_ptr<origin::logging::Formatter> ptr;

    MockFormatterSt() = default;
    explicit MockFormatterSt(std::unique_ptr<origin::logging::Formatter> formatter)
        : ptr(std::move(formatter))
    {
    }
    explicit MockFormatterSt(origin::logging::Formatter* formatter) : ptr(formatter) {}
};

struct MockTaskPoolSt {
    std::shared_ptr<origin::logging::TaskPool> ptr;

    explicit MockTaskPoolSt(std::shared_ptr<origin::logging::TaskPool> task_pool)
        : ptr(std::move(task_pool))
    {
    }
    // explicit MockTaskPoolSt(origin::logging::TaskPool *task_pool) : ptr(task_pool) {}
};

namespace logging_test {
const std::vector<origin::logging::LogLevel> log_levels = {origin::logging::LogLevel::Trace,
                                                           origin::logging::LogLevel::Debug,
                                                           origin::logging::LogLevel::Info,
                                                           origin::logging::LogLevel::Warn,
                                                           origin::logging::LogLevel::Error,
                                                           origin::logging::LogLevel::Fatal,
                                                           origin::logging::LogLevel::Off};

const std::vector<LogLevelC> c_log_levels = {LOG_LEVEL_C_TRACE,
                                             LOG_LEVEL_C_DEBUG,
                                             LOG_LEVEL_C_INFO,
                                             LOG_LEVEL_C_WARN,
                                             LOG_LEVEL_C_ERROR,
                                             LOG_LEVEL_C_FATAL,
                                             LOG_LEVEL_C_OFF};

int32_t diff_log_level(origin::logging::LogLevel a, origin::logging::LogLevel b);
std::string get_logger_name(const testing::TestInfo* test_info);

std::string get_log_dir();

SinkSt* create_mock_sink_st(std::shared_ptr<origin::logging::Sink> sink);
void destroy_mock_sink_st(SinkSt* sink);

LoggerSt* create_mock_logger_st(std::shared_ptr<origin::logging::Logger> logger);
void destroy_mock_logger_st(LoggerSt* logger);

FormatterSt* create_mock_formatter_st(std::unique_ptr<origin::logging::Formatter> formatter);
void destroy_mock_formatter_st(FormatterSt* formatter);

TaskPoolSt* create_mock_task_pool_st(std::shared_ptr<origin::logging::TaskPool> task_pool);
void destroy_mock_task_pool_st(TaskPoolSt* task_pool);

}  // namespace logging_test
#endif  // TEST_LOGGING_DETAIL_COMMON_H
