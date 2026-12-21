/**
 * @file test_root_logger.cpp
 * @brief test_root_logger 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/sync_logger.hpp"
#include "origin/logging/logging.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

using namespace logging_test;
using namespace origin::logging;

namespace logging_test {
class TestRootLogger : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;

    void init_logger(const testing::TestInfo* test_info_);
    std::string name_;
    std::shared_ptr<SyncLogger> logger_;
    std::shared_ptr<LogContentBufferSink> sink_ = create_sink<LogContentBufferSink>();
};

void TestRootLogger::SetUp()
{
    remove_all();
    sink_->enable_debug_info(false);
}

void TestRootLogger::TearDown()
{
    sink_->clear();
    remove_all();
}

void TestRootLogger::init_logger(const testing::TestInfo* test_info_)
{
    name_ = get_logger_name(test_info_);
    logger_ = create_logger<SyncLogger>(name_, sink_);
    set_root_logger(logger_);
    set_level(LogLevel::Trace);
    sink_->set_level(LogLevel::Trace);
}

TEST_F(TestRootLogger, set_and_get_root_logger)
{
    init_logger(test_info_);
    EXPECT_EQ(root_logger()->name(), logger_->name());
    EXPECT_EQ(level(), logger_->level());
    EXPECT_EQ(root_logger()->level(), logger_->level());
}

TEST_F(TestRootLogger, get_root_logger_failed_when_nullptr)
{
    EXPECT_EQ(root_logger(), nullptr);
}

TEST_F(TestRootLogger, log_level_filter)
{
    init_logger(test_info_);
    for (const LogLevel filter_level : log_levels) {
        set_level(filter_level);
        for (const LogLevel log_level : log_levels) {
            log(LOG_SRC_LOCAL,
                log_level,
                "FileterLevel: {}, Level: {}.",
                log_level_full_name(filter_level),
                log_level_full_name(log_level));
        }
        if (filter_level != LogLevel::Off) {
            EXPECT_EQ(sink_->buffer().size(), diff_log_level(LogLevel::Fatal, level()) + 1)
                << log_level_full_name(filter_level);
        } else {
            EXPECT_EQ(sink_->buffer().size(), 0);
        }
        sink_->clear();
    }
}

TEST_F(TestRootLogger, flush_level_filter)
{
    init_logger(test_info_);
    for (const LogLevel flush_level : log_levels) {
        // 设置刷新等级
        flush_on(flush_level);
        for (uint32_t i = 0; i < log_levels.size(); ++i) {
            const LogLevel level = log_levels[i];
            if (level == LogLevel::Off) {
                break;
            }
            log(LOG_SRC_LOCAL, level, "{}", i);
            if (!should_flush(level)) {
                EXPECT_EQ(sink_->buffer().size(), i + 1);
                EXPECT_EQ(sink_->disk().size(), 0);
            } else {
                EXPECT_EQ(sink_->buffer().size(), 0);
                EXPECT_EQ(sink_->disk().size(), i + 1);
            }
        }
        sink_->clear();
    }
}

TEST_F(TestRootLogger, flush)
{
    init_logger(test_info_);
    constexpr uint32_t kMaxItemCnt = 100;
    for (uint32_t i = 0; i < kMaxItemCnt; ++i) {
        error(LOG_SRC_LOCAL, "{}", i);
        EXPECT_EQ(sink_->buffer().size(), i + 1);
        EXPECT_EQ(sink_->disk().size(), 0);
    }
    flush();
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kMaxItemCnt);
}

TEST_F(TestRootLogger, log_function)
{
    init_logger(test_info_);
    constexpr uint32_t kLogCount = 100;
    for (uint32_t i = 0; i < kLogCount; ++i) {
        // trace
        trace(LOG_SRC_LOCAL, "{}", i);
        trace("{}", i);
        trace(LOG_SRC_LOCAL, "{}", i);
        trace("{}", i);
        // debug
        debug(LOG_SRC_LOCAL, "{}", i);
        debug("{}", i);
        debug(LOG_SRC_LOCAL, "{}", i);
        debug("{}", i);
        // info
        info(LOG_SRC_LOCAL, "{}", i);
        info("{}", i);
        info(LOG_SRC_LOCAL, "{}", i);
        info("{}", i);
        // warn
        warn(LOG_SRC_LOCAL, "{}", i);
        warn("{}", i);
        warn(LOG_SRC_LOCAL, "{}", i);
        warn("{}", i);
        // error
        error(LOG_SRC_LOCAL, "{}", i);
        error("{}", i);
        error(LOG_SRC_LOCAL, "{}", i);
        error("{}", i);
        // fatal
        fatal(LOG_SRC_LOCAL, "{}", i);
        fatal("{}", i);
        fatal(LOG_SRC_LOCAL, "{}", i);
        fatal("{}", i);
    }

    flush();
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kLogCount * (log_levels.size() - 1) * 4);
}

TEST_F(TestRootLogger, log_level)
{
    init_logger(test_info_);
    for (const LogLevel filter_level : log_levels) {
        set_level(filter_level);
        EXPECT_EQ(level(), filter_level);
        for (const LogLevel level : log_levels) {
            if (filter_level != LogLevel::Off) {
                EXPECT_TRUE(should_log(filter_level));
            } else {
                if (level >= filter_level && level != LogLevel::Off) {
                    EXPECT_TRUE(should_log(filter_level));
                } else {
                    EXPECT_FALSE(should_log(filter_level));
                }
            }
        }
    }
}

TEST_F(TestRootLogger, set_level_failed_when_root_logger_nullptr)
{
    EXPECT_THROW(set_level(LogLevel::Info), std::runtime_error);
}

TEST_F(TestRootLogger, level_failed_when_root_logger_nullptr)
{
    EXPECT_THROW(level(), std::runtime_error);
}

TEST_F(TestRootLogger, should_log_failed_when_root_logger_nullptr)
{
    EXPECT_THROW(should_log(LogLevel::Info), std::runtime_error);
}

TEST_F(TestRootLogger, flush_on)
{
    init_logger(test_info_);
    for (const LogLevel flush_level : log_levels) {
        flush_on(flush_level);
        EXPECT_EQ(logger_->flush_level(), flush_level);
        for (const LogLevel level : log_levels) {
            if (flush_level != LogLevel::Off) {
                EXPECT_TRUE(should_flush(flush_level));
            } else {
                if (level >= flush_level && level != LogLevel::Off) {
                    EXPECT_TRUE(should_flush(flush_level));
                } else {
                    EXPECT_FALSE(should_flush(flush_level));
                }
            }
        }
    }
}

TEST_F(TestRootLogger, flush_on_failed_when_root_logger_nullptr)
{
    EXPECT_THROW(flush_on(LogLevel::Info), std::runtime_error);
}

TEST_F(TestRootLogger, flush_level_failed_when_root_logger_nullptr)
{
    EXPECT_THROW(flush_level(), std::runtime_error);
}

TEST_F(TestRootLogger, should_flush_failed_when_root_logger_nullptr)
{
    EXPECT_THROW(should_flush(LogLevel::Info), std::runtime_error);
}

TEST_F(TestRootLogger, set_pattern)
{
    init_logger(test_info_);
    set_pattern("%v");
    for (uint32_t i = 0; i < 100; i++) {
        error("{}", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(TestRootLogger, set_pattern_failed_when_empty)
{
    init_logger(test_info_);
    set_pattern("%v");
    error("test");
    EXPECT_EQ("test", sink_->buffer()[0]);
    EXPECT_THROW(set_pattern(""), std::invalid_argument);
    error("test");
    EXPECT_EQ("test", sink_->buffer()[1]);
}

TEST_F(TestRootLogger, set_pattern_failed_when_root_logger_nullptr)
{
    EXPECT_THROW(set_pattern("%v"), std::runtime_error);
}

TEST_F(TestRootLogger, set_formatter)
{
    init_logger(test_info_);
    const std::unique_ptr<Formatter> formatter = std::make_unique<PatternFormatter>("%v");
    set_formatter(formatter);
    for (uint32_t i = 0; i < 100; i++) {
        error("{}", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(TestRootLogger, set_formatter_failed_when_formatter_nullptr)
{
    init_logger(test_info_);
    set_pattern("%v");
    error("test");
    EXPECT_EQ("test", sink_->buffer()[0]);
    set_formatter(nullptr);
    error("test");
    EXPECT_EQ("test", sink_->buffer()[1]);
}

TEST_F(TestRootLogger, set_formatter_failed_when_root_logger_nullptr)
{
    const std::unique_ptr<Formatter> formatter = std::make_unique<PatternFormatter>("%v");
    EXPECT_THROW(set_formatter(formatter), std::runtime_error);
}
}  // namespace logging_test
