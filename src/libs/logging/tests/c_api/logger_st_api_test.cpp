/**
 * @file logger_st_api_test.cpp
 * @brief logger_st_api_test 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "origin/logging/c/logging_c.h"
#include "origin/logging/log_level.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

using namespace origin::logging;

namespace logging_test {

class LoggerStApiTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;

    std::string_view logger_name_ = "LoggerStApiTest";
    std::shared_ptr<LogContentBufferSink> sink_ = std::make_shared<LogContentBufferSink>();
    SinkSt* sink_st_ = create_mock_sink_st(sink_);
    LoggerSt* null_logger_ = create_mock_logger_st(nullptr);
    FormatterSt* null_formatter_ = create_mock_formatter_st(nullptr);
    SinkSt const* sinks_[1] = {sink_st_};
    LoggerSt* logger_st_ = origin_create_sync_logger(logger_name_.data(), sinks_, 1);
};

void LoggerStApiTest::SetUp()
{
    ASSERT_NE(logger_st_, nullptr);
    sink_->set_level(LogLevel::Trace);
    sink_->enable_debug_info(false);
}

void LoggerStApiTest::TearDown()
{
    destroy_mock_logger_st(null_logger_);
    destroy_mock_sink_st(sink_st_);
    destroy_mock_formatter_st(null_formatter_);
    origin_destroy_logger(logger_st_);
}

TEST_F(LoggerStApiTest, GetName)
{
    EXPECT_STREQ(origin_logger_name(logger_st_), logger_name_.data());
}

TEST_F(LoggerStApiTest, GetNameFailedWhenLoggerNullptr)
{
    EXPECT_STREQ(origin_logger_name(nullptr), "");
    EXPECT_STREQ(origin_logger_name(null_logger_), "");
}

TEST_F(LoggerStApiTest, SetLevel)
{
    for (const LogLevelC filter_level : c_log_levels) {
        origin_logger_set_level(logger_st_, filter_level);
        EXPECT_EQ(origin_logger_level(logger_st_), filter_level);
        for (const LogLevelC level : c_log_levels) {
            if (filter_level != LOG_LEVEL_C_OFF) {
                EXPECT_TRUE(origin_logger_should_log(logger_st_, filter_level));
            } else {
                if (level >= filter_level && level != LOG_LEVEL_C_OFF) {
                    EXPECT_TRUE(origin_logger_should_log(logger_st_, filter_level));
                } else {
                    EXPECT_FALSE(origin_logger_should_log(logger_st_, filter_level));
                }
            }
        }
    }
}

TEST_F(LoggerStApiTest, SetLevelFailedWhenLevelInvalid)
{
    origin_logger_set_level(logger_st_, LOG_LEVEL_C_TRACE);
    origin_logger_set_level(logger_st_, kInvalidLevelC);
    EXPECT_EQ(origin_logger_level(logger_st_), LOG_LEVEL_C_TRACE);
}

TEST_F(LoggerStApiTest, SetLevelFailedWhenLoggerNullptr)
{
    origin_logger_set_level(nullptr, LOG_LEVEL_C_TRACE);
    origin_logger_set_level(null_logger_, LOG_LEVEL_C_TRACE);
}

TEST_F(LoggerStApiTest, GetLevelFailedWhenLoggerNullptr)
{
    EXPECT_EQ(origin_logger_level(nullptr), LOG_LEVEL_C_OFF);
    EXPECT_EQ(origin_logger_level(null_logger_), LOG_LEVEL_C_OFF);
}

TEST_F(LoggerStApiTest, ShouldLogFalseWhenLoggerNullptr)
{
    EXPECT_FALSE(origin_logger_should_log(nullptr, LOG_LEVEL_C_ERROR));
    EXPECT_FALSE(origin_logger_should_log(null_logger_, LOG_LEVEL_C_ERROR));
}

TEST_F(LoggerStApiTest, ShouldLogFalseWhenLevelInvalid)
{
    EXPECT_FALSE(origin_logger_should_log(logger_st_, kInvalidLevelC));
}

TEST_F(LoggerStApiTest, FlushOn)
{
    for (const LogLevelC flush_level : c_log_levels) {
        origin_logger_flush_on(logger_st_, flush_level);
        EXPECT_EQ(origin_logger_flush_level(logger_st_), flush_level);
        for (const LogLevelC level : c_log_levels) {
            if (flush_level != LOG_LEVEL_C_OFF) {
                EXPECT_TRUE(origin_logger_should_flush(logger_st_, flush_level));
            } else {
                if (level >= flush_level && level != LOG_LEVEL_C_OFF) {
                    EXPECT_TRUE(origin_logger_should_flush(logger_st_, flush_level));
                } else {
                    EXPECT_FALSE(origin_logger_should_flush(logger_st_, flush_level));
                }
            }
        }
    }
}

TEST_F(LoggerStApiTest, FlushOnFailedWhenLevelInvalid)
{
    origin_logger_flush_on(logger_st_, LOG_LEVEL_C_TRACE);
    EXPECT_EQ(origin_logger_flush_level(logger_st_), LOG_LEVEL_C_TRACE);

    origin_logger_flush_on(logger_st_, kInvalidLevelC);
    EXPECT_EQ(origin_logger_flush_level(logger_st_), LOG_LEVEL_C_TRACE);
}

TEST_F(LoggerStApiTest, FlushOnFailedWhenLoggerNullptr)
{
    origin_logger_flush_on(nullptr, LOG_LEVEL_C_TRACE);
    origin_logger_flush_on(null_logger_, LOG_LEVEL_C_TRACE);
}

TEST_F(LoggerStApiTest, GetFlushLevelFailedWhenLoggerNullptr)
{
    EXPECT_EQ(origin_logger_flush_level(nullptr), LOG_LEVEL_C_OFF);
    EXPECT_EQ(origin_logger_flush_level(null_logger_), LOG_LEVEL_C_OFF);
}

TEST_F(LoggerStApiTest, ShouldFlushFalseWhenLoggerNullptr)
{
    EXPECT_FALSE(origin_logger_should_flush(nullptr, LOG_LEVEL_C_ERROR));
    EXPECT_FALSE(origin_logger_should_flush(null_logger_, LOG_LEVEL_C_ERROR));
}

TEST_F(LoggerStApiTest, ShouldFlushFalseWhenLevelInvalid)
{
    EXPECT_FALSE(origin_logger_should_flush(logger_st_, kInvalidLevelC));
}

TEST_F(LoggerStApiTest, SetPattern)
{
    origin_logger_set_level(logger_st_, LOG_LEVEL_C_TRACE);

    origin_logger_set_pattern(logger_st_, "%v");
    for (uint32_t i = 0; i < 10; i++) {
        ORIGIN_LOGGER_ERROR(logger_st_, "%u", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(LoggerStApiTest, SetPatternFailedWhenLoggerNullptr)
{
    origin_logger_set_pattern(nullptr, "%v");
    origin_logger_set_pattern(null_logger_, "%v");
}

TEST_F(LoggerStApiTest, SetPatternFailedWhenPatternNullptr)
{
    origin_logger_set_pattern(logger_st_, nullptr);
    ORIGIN_LOGGER_ERROR(logger_st_, "test");
    EXPECT_NE("test", sink_->buffer()[0]);
}

TEST_F(LoggerStApiTest, SetPatternFailedWhenPatternEmpty)
{
    origin_logger_set_pattern(logger_st_, "");
    ORIGIN_LOGGER_ERROR(logger_st_, "test");
    EXPECT_NE("test", sink_->buffer()[0]);
}

TEST_F(LoggerStApiTest, SetFormatter)
{
    origin_logger_set_level(logger_st_, LOG_LEVEL_C_TRACE);

    FormatterSt* formatter = origin_create_pattern_formatter("%v");
    origin_logger_set_formatter(logger_st_, formatter);
    origin_destroy_formatter(formatter);

    for (uint32_t i = 0; i < 10; i++) {
        ORIGIN_LOGGER_ERROR(logger_st_, "%u", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(LoggerStApiTest, SetFormatterFailedWhenLoggerNullptr)
{
    FormatterSt* formatter = origin_create_pattern_formatter("%v");
    origin_logger_set_formatter(nullptr, formatter);
    origin_logger_set_formatter(null_logger_, formatter);
    origin_destroy_formatter(formatter);
}

TEST_F(LoggerStApiTest, SetFormatterFailedWhenFormatterNullptr)
{
    origin_logger_set_formatter(logger_st_, nullptr);
    origin_logger_set_formatter(logger_st_, null_formatter_);
}

TEST_F(LoggerStApiTest, LogFailedWhenLoggerNullptr)
{
    ORIGIN_LOGGER_LOG(nullptr, LOG_LEVEL_C_ERROR, "Test LoggerSt public api.");
    ORIGIN_LOGGER_LOG(null_logger_, LOG_LEVEL_C_ERROR, "Test LoggerSt public api.");
}

TEST_F(LoggerStApiTest, LogFailedWhenLevelInvalid)
{
    ORIGIN_LOGGER_LOG(logger_st_, kInvalidLevelC, "Test LoggerSt public api.");
    EXPECT_EQ(sink_->buffer().size(), 0);
}

TEST_F(LoggerStApiTest, LogFailedWhenFormatNullptr)
{
    ORIGIN_LOGGER_ERROR(logger_st_, nullptr);
    EXPECT_EQ(sink_->buffer().size(), 0);
}

TEST_F(LoggerStApiTest, FlushFailedWhenLoggerNullptr)
{
    ORIGIN_LOGGER_ERROR(logger_st_, "Test LoggerSt public api.");
    EXPECT_EQ(sink_->buffer().size(), 1);
    origin_logger_flush(nullptr);
    origin_logger_flush(null_logger_);
    EXPECT_EQ(sink_->buffer().size(), 1);
    EXPECT_EQ(sink_->disk().size(), 0);
}

}  // namespace logging_test
