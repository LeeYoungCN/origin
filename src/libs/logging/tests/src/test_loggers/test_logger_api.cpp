/**
 * @file test_logger_api.cpp
 * @brief test_logger_api 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/loggers/sync_logger.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

using namespace logging_test;
using namespace origin::logging;

namespace logging_test {

class TestLoggerApi : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};

    void init_logger(const testing::TestInfo* test_info);
    std::shared_ptr<SyncLogger> logger_;
    std::shared_ptr<LogContentBufferSink> sink_ = std::make_shared<LogContentBufferSink>();
};

void TestLoggerApi::init_logger(const testing::TestInfo* test_info)
{
    const std::string name = get_logger_name(test_info);
    logger_ = std::make_shared<SyncLogger>(name, sink_);
}

TEST_F(TestLoggerApi, log_level)
{
    init_logger(test_info_);
    for (const LogLevel filter_level : log_levels) {
        logger_->set_level(filter_level);
        EXPECT_EQ(logger_->level(), filter_level);
        for (const LogLevel level : log_levels) {
            if (filter_level != LogLevel::Off) {
                EXPECT_TRUE(logger_->should_log(filter_level));
            } else {
                if (level >= filter_level && level != LogLevel::Off) {
                    EXPECT_TRUE(logger_->should_log(filter_level));
                } else {
                    EXPECT_FALSE(logger_->should_log(filter_level));
                }
            }
        }
    }
}

TEST_F(TestLoggerApi, flush_level)
{
    init_logger(test_info_);
    for (const LogLevel flush_level : log_levels) {
        logger_->flush_on(flush_level);
        EXPECT_EQ(logger_->flush_level(), flush_level);
        for (const LogLevel level : log_levels) {
            if (flush_level != LogLevel::Off) {
                EXPECT_TRUE(logger_->should_flush(flush_level));
            } else {
                if (level >= flush_level && level != LogLevel::Off) {
                    EXPECT_TRUE(logger_->should_flush(flush_level));
                } else {
                    EXPECT_FALSE(logger_->should_flush(flush_level));
                }
            }
        }
    }
}

TEST_F(TestLoggerApi, set_pattern)
{
    init_logger(test_info_);
    logger_->set_pattern("%v");
    for (uint32_t i = 0; i < 100; i++) {
        logger_->error("{}", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(TestLoggerApi, message_uses_string_view)
{
    init_logger(test_info_);
    logger_->set_pattern("%v");
    logger_->info(std::string("string"));
    logger_->info(std::string_view("view"));
    EXPECT_EQ("string", sink_->buffer()[0]);
    EXPECT_EQ("view", sink_->buffer()[1]);
}

TEST_F(TestLoggerApi, set_pattern_failed_when_empty)
{
    init_logger(test_info_);
    logger_->set_pattern("%v");
    logger_->error("test");
    EXPECT_EQ("test", sink_->buffer()[0]);
    EXPECT_THROW(logger_->set_pattern(""), std::invalid_argument);
    logger_->error("test");
    EXPECT_EQ("test", sink_->buffer()[1]);
}

TEST_F(TestLoggerApi, set_formatter)
{
    init_logger(test_info_);
    sink_->set_level(LogLevel::Trace);
    logger_->set_level(LogLevel::Trace);
    const std::unique_ptr<Formatter> formatter = std::make_unique<PatternFormatter>("%v");
    logger_->set_formatter(formatter);
    for (uint32_t i = 0; i < 100; i++) {
        logger_->error("{}", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(TestLoggerApi, set_formatter_failed_when_nullptr)
{
    init_logger(test_info_);
    logger_->set_pattern("%v");
    logger_->error("test");
    EXPECT_EQ("test", sink_->buffer()[0]);
    logger_->set_formatter(nullptr);
    logger_->error("test");
    EXPECT_EQ("test", sink_->buffer()[1]);
}

}  // namespace logging_test
