/**
 * @file test_logger_st_api.cpp
 * @brief test_logger_st_api 测试。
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

class TestLoggerStApi : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;

    std::string_view logger_name_ = "TestLoggerStApi";
    std::shared_ptr<LogContentBufferSink> sink_ = std::make_shared<LogContentBufferSink>();
    SinkSt* sink_st_ = create_mock_sink_st(sink_);
    LoggerSt* null_logger_ = create_mock_logger_st(nullptr);
    FormatterSt* null_formatter_ = create_mock_formatter_st(nullptr);
    SinkSt const* sinks_[1] = {sink_st_};
    LoggerSt* logger_st_ = origin_create_sync_logger(logger_name_.data(), sinks_, 1);
};

void TestLoggerStApi::SetUp()
{
    ASSERT_NE(logger_st_, nullptr);
    sink_->set_level(LogLevel::Trace);
    sink_->enable_debug_info(false);
}

void TestLoggerStApi::TearDown()
{
    destroy_mock_logger_st(null_logger_);
    destroy_mock_sink_st(sink_st_);
    destroy_mock_formatter_st(null_formatter_);
    origin_destroy_logger(logger_st_);
}

TEST_F(TestLoggerStApi, get_name)
{
    EXPECT_STREQ(origin_logger_name(logger_st_), logger_name_.data());
}

TEST_F(TestLoggerStApi, get_name_failed_when_logger_nullptr)
{
    EXPECT_STREQ(origin_logger_name(nullptr), "");
    EXPECT_STREQ(origin_logger_name(null_logger_), "");
}

TEST_F(TestLoggerStApi, set_level)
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

TEST_F(TestLoggerStApi, set_level_failed_when_level_invalid)
{
    origin_logger_set_level(logger_st_, LOG_LEVEL_C_TRACE);
    origin_logger_set_level(logger_st_, kInvalidLevelC);
    EXPECT_EQ(origin_logger_level(logger_st_), LOG_LEVEL_C_TRACE);
}

TEST_F(TestLoggerStApi, set_level_failed_when_logger_nullptr)
{
    origin_logger_set_level(nullptr, LOG_LEVEL_C_TRACE);
    origin_logger_set_level(null_logger_, LOG_LEVEL_C_TRACE);
}

TEST_F(TestLoggerStApi, get_level_failed_when_logger_nullptr)
{
    EXPECT_EQ(origin_logger_level(nullptr), LOG_LEVEL_C_OFF);
    EXPECT_EQ(origin_logger_level(null_logger_), LOG_LEVEL_C_OFF);
}

TEST_F(TestLoggerStApi, should_log_false_when_logger_nullptr)
{
    EXPECT_FALSE(origin_logger_should_log(nullptr, LOG_LEVEL_C_ERROR));
    EXPECT_FALSE(origin_logger_should_log(null_logger_, LOG_LEVEL_C_ERROR));
}

TEST_F(TestLoggerStApi, should_log_false_when_level_invalid)
{
    EXPECT_FALSE(origin_logger_should_log(logger_st_, kInvalidLevelC));
}

TEST_F(TestLoggerStApi, flush_on)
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

TEST_F(TestLoggerStApi, flush_on_failed_when_level_invalid)
{
    origin_logger_flush_on(logger_st_, LOG_LEVEL_C_TRACE);
    EXPECT_EQ(origin_logger_flush_level(logger_st_), LOG_LEVEL_C_TRACE);

    origin_logger_flush_on(logger_st_, kInvalidLevelC);
    EXPECT_EQ(origin_logger_flush_level(logger_st_), LOG_LEVEL_C_TRACE);
}

TEST_F(TestLoggerStApi, flush_on_failed_when_logger_nullptr)
{
    origin_logger_flush_on(nullptr, LOG_LEVEL_C_TRACE);
    origin_logger_flush_on(null_logger_, LOG_LEVEL_C_TRACE);
}

TEST_F(TestLoggerStApi, get_flush_level_failed_when_logger_nullptr)
{
    EXPECT_EQ(origin_logger_flush_level(nullptr), LOG_LEVEL_C_OFF);
    EXPECT_EQ(origin_logger_flush_level(null_logger_), LOG_LEVEL_C_OFF);
}

TEST_F(TestLoggerStApi, should_flush_false_when_logger_nullptr)
{
    EXPECT_FALSE(origin_logger_should_flush(nullptr, LOG_LEVEL_C_ERROR));
    EXPECT_FALSE(origin_logger_should_flush(null_logger_, LOG_LEVEL_C_ERROR));
}

TEST_F(TestLoggerStApi, should_flush_false_when_level_invalid)
{
    EXPECT_FALSE(origin_logger_should_flush(logger_st_, kInvalidLevelC));
}

TEST_F(TestLoggerStApi, set_pattern)
{
    origin_logger_set_level(logger_st_, LOG_LEVEL_C_TRACE);

    origin_logger_set_pattern(logger_st_, "%v");
    for (uint32_t i = 0; i < 10; i++) {
        ORIGIN_LOGGER_ERROR(logger_st_, "%u", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(TestLoggerStApi, set_pattern_failed_when_logger_nullptr)
{
    origin_logger_set_pattern(nullptr, "%v");
    origin_logger_set_pattern(null_logger_, "%v");
}

TEST_F(TestLoggerStApi, set_pattern_failed_when_pattern_nullptr)
{
    origin_logger_set_pattern(logger_st_, nullptr);
    ORIGIN_LOGGER_ERROR(logger_st_, "test");
    EXPECT_NE("test", sink_->buffer()[0]);
}

TEST_F(TestLoggerStApi, set_pattern_failed_when_pattern_empty)
{
    origin_logger_set_pattern(logger_st_, "");
    ORIGIN_LOGGER_ERROR(logger_st_, "test");
    EXPECT_NE("test", sink_->buffer()[0]);
}

TEST_F(TestLoggerStApi, set_formatter)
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

TEST_F(TestLoggerStApi, set_formatter_failed_when_logger_nullptr)
{
    FormatterSt* formatter = origin_create_pattern_formatter("%v");
    origin_logger_set_formatter(nullptr, formatter);
    origin_logger_set_formatter(null_logger_, formatter);
    origin_destroy_formatter(formatter);
}

TEST_F(TestLoggerStApi, set_formatter_failed_when_formatter_nullptr)
{
    origin_logger_set_formatter(logger_st_, nullptr);
    origin_logger_set_formatter(logger_st_, null_formatter_);
}

TEST_F(TestLoggerStApi, log_failed_when_logger_nullptr)
{
    ORIGIN_LOGGER_LOG(nullptr, LOG_LEVEL_C_ERROR, "Test LoggerSt public api.");
    ORIGIN_LOGGER_LOG(null_logger_, LOG_LEVEL_C_ERROR, "Test LoggerSt public api.");
}

TEST_F(TestLoggerStApi, log_failed_when_level_invalid)
{
    ORIGIN_LOGGER_LOG(logger_st_, kInvalidLevelC, "Test LoggerSt public api.");
    EXPECT_EQ(sink_->buffer().size(), 0);
}

TEST_F(TestLoggerStApi, log_failed_when_formtat_nullptr)
{
    ORIGIN_LOGGER_ERROR(logger_st_, nullptr);
    EXPECT_EQ(sink_->buffer().size(), 0);
}

TEST_F(TestLoggerStApi, flush_failed_when_logger_nullptr)
{
    ORIGIN_LOGGER_ERROR(logger_st_, "Test LoggerSt public api.");
    EXPECT_EQ(sink_->buffer().size(), 1);
    origin_logger_flush(nullptr);
    origin_logger_flush(null_logger_);
    EXPECT_EQ(sink_->buffer().size(), 1);
    EXPECT_EQ(sink_->disk().size(), 0);
}

}  // namespace logging_test
