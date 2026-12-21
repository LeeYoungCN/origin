/**
 * @file test_root_logger_c.cpp
 * @brief test_root_logger_c 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "origin/logging/c/logging_c.h"
#include "origin/logging/log_level.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

using namespace origin::logging;

namespace logging_test {

class RootLoggerCTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;
    void init_root_logger(const testing::TestInfo* test_info);

    std::shared_ptr<LogContentBufferSink> sink_ = std::make_shared<LogContentBufferSink>();
    LoggerSt* logger_st_ = nullptr;
    SinkSt* sink_st_ = create_mock_sink_st(sink_);
    SinkSt const* sinks_[1] = {sink_st_};
    LoggerSt* null_logger_ = create_mock_logger_st(nullptr);
    FormatterSt* null_formatter_ = create_mock_formatter_st(nullptr);
};

void RootLoggerCTest::SetUp()
{
    sink_->set_level(LogLevel::Trace);
    sink_->enable_debug_info(false);
    origin_logging_shutdown();
}

void RootLoggerCTest::TearDown()
{
    destroy_mock_sink_st(sink_st_);
    origin_destroy_logger(logger_st_);
    destroy_mock_logger_st(null_logger_);
    destroy_mock_formatter_st(null_formatter_);
    origin_logging_shutdown();
}

void RootLoggerCTest::init_root_logger(const testing::TestInfo* test_info)
{
    const std::string name = get_logger_name(test_info);
    logger_st_ = origin_create_sync_logger(name.data(), sinks_, 1);
    ASSERT_NE(logger_st_, nullptr);
    origin_logging_set_root_logger(logger_st_);
    origin_logging_set_level(LOG_LEVEL_C_TRACE);
}

TEST_F(RootLoggerCTest, SetAndGetRootLogger)
{
    const std::string name = get_logger_name(test_info_);
    logger_st_ = origin_create_sync_logger(name.data(), sinks_, 1);
    ASSERT_NE(logger_st_, nullptr);
    origin_logging_set_root_logger(logger_st_);
    const auto root_logger = origin_logging_root_logger();
    ASSERT_NE(root_logger, nullptr);
    EXPECT_EQ(origin_logger_name(root_logger), name);
    origin_destroy_logger(root_logger);
}

TEST_F(RootLoggerCTest, SetRootLoggerFailedWhenLoggerNullptr)
{
    init_root_logger(test_info_);

    origin_logging_set_root_logger(nullptr);
    const auto root_logger = origin_logging_root_logger();
    ASSERT_NE(root_logger, nullptr);
    EXPECT_EQ(origin_logger_name(root_logger), origin_logger_name(logger_st_));
    origin_destroy_logger(root_logger);
}

TEST_F(RootLoggerCTest, SetRootLoggerFailedWhenLoggerPtrNullptr)
{
    init_root_logger(test_info_);

    origin_logging_set_root_logger(null_logger_);
    const auto root_logger = origin_logging_root_logger();
    ASSERT_NE(root_logger, nullptr);
    EXPECT_EQ(origin_logger_name(root_logger), origin_logger_name(logger_st_));
    origin_destroy_logger(root_logger);
}

TEST_F(RootLoggerCTest, GetRootLoggerFailedWhenNonexist)
{
    EXPECT_EQ(origin_logging_root_logger(), nullptr);
}

TEST_F(RootLoggerCTest, LogMacros)
{
    init_root_logger(test_info_);

    constexpr uint32_t kLogCount = 100;
    for (uint32_t i = 0; i < kLogCount; ++i) {
        ORIGIN_LOGGING_TRACE(
            "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_TRACE), i);
        ORIGIN_LOGGING_DEBUG(
            "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_DEBUG), i);
        ORIGIN_LOGGING_INFO(
            "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_INFO), i);
        ORIGIN_LOGGING_WARN(
            "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_WARN), i);
        ORIGIN_LOGGING_ERROR(
            "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_ERROR), i);
        ORIGIN_LOGGING_FATAL(
            "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_FATAL), i);
    }

    sink_->flush();
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kLogCount * (log_levels.size() - 1));
}

TEST_F(RootLoggerCTest, LogFlush)
{
    init_root_logger(test_info_);
    constexpr uint32_t kMaxItemCnt = 100;
    for (uint32_t i = 0; i < kMaxItemCnt; ++i) {
        ORIGIN_LOGGING_ERROR("test log: %u", i);
        EXPECT_EQ(sink_->buffer().size(), i + 1);
        EXPECT_EQ(sink_->disk().size(), 0);
    }
    origin_logging_flush();
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kMaxItemCnt);
}

TEST_F(RootLoggerCTest, LogLevelFilter)
{
    init_root_logger(test_info_);

    for (const LogLevelC filter_level : c_log_levels) {
        origin_logging_set_level(filter_level);
        for (const LogLevelC log_level : c_log_levels) {
            ORIGIN_LOGGING_LOG(log_level,
                               "FilterLevel: [%s], Level: [%s].",
                               origin_log_level_full_name(filter_level),
                               origin_log_level_full_name(log_level));
        }
        if (filter_level != LOG_LEVEL_C_OFF) {
            EXPECT_EQ(sink_->buffer().size(), LOG_LEVEL_C_FATAL - origin_logging_level() + 1);
        } else {
            EXPECT_EQ(sink_->buffer().size(), 0);
        }
        sink_->clear();
    }
}

TEST_F(RootLoggerCTest, FlushLevelFilter)
{
    init_root_logger(test_info_);

    for (LogLevelC const flush_level : c_log_levels) {
        // 设置刷新等级
        origin_logging_flush_on(flush_level);
        for (uint32_t i = 0; i < c_log_levels.size(); ++i) {
            LogLevelC const level = c_log_levels[i];
            if (level == LOG_LEVEL_C_OFF) {
                break;
            }
            ORIGIN_LOGGING_LOG(level,
                               "FlushLevel: [%s], Level: [%s].",
                               origin_log_level_abbr_name(flush_level),
                               origin_log_level_abbr_name(level));

            if (flush_level == LOG_LEVEL_C_OFF || level < flush_level) {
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

TEST_F(RootLoggerCTest, SetAndGetLevel)
{
    init_root_logger(test_info_);
    for (const LogLevelC filter_level : c_log_levels) {
        origin_logging_set_level(filter_level);
        EXPECT_EQ(origin_logging_level(), filter_level);
        for (const LogLevelC level : c_log_levels) {
            if (filter_level != LOG_LEVEL_C_OFF) {
                EXPECT_TRUE(origin_logging_should_log(filter_level));
            } else {
                if (level >= filter_level && level != LOG_LEVEL_C_OFF) {
                    EXPECT_TRUE(origin_logging_should_log(filter_level));
                } else {
                    EXPECT_FALSE(origin_logging_should_log(filter_level));
                }
            }
        }
    }
}

TEST_F(RootLoggerCTest, SetLevelFailedWhenLevelInvalid)
{
    init_root_logger(test_info_);
    origin_logging_set_level(kInvalidLevelC);
    EXPECT_EQ(origin_logging_level(), LOG_LEVEL_C_TRACE);
}

TEST_F(RootLoggerCTest, SetLevelFailedWhenRootLoggerNullptr)
{
    origin_logging_set_level(LOG_LEVEL_C_INFO);
}

TEST_F(RootLoggerCTest, GetLevelFailedWhenRootLoggerNullptr)
{
    EXPECT_EQ(origin_logging_level(), LOG_LEVEL_C_OFF);
}

TEST_F(RootLoggerCTest, ShouldLogFalseWhenLevelInvalid)
{
    init_root_logger(test_info_);
    EXPECT_FALSE(origin_logging_should_log(kInvalidLevelC));
}

TEST_F(RootLoggerCTest, ShouldLogFalseWhenRootLoggerNullptr)
{
    EXPECT_FALSE(origin_logging_should_log(LOG_LEVEL_C_OFF));
}

TEST_F(RootLoggerCTest, FlushOn)
{
    init_root_logger(test_info_);
    for (const LogLevelC filter_level : c_log_levels) {
        origin_logging_flush_on(filter_level);
        EXPECT_EQ(origin_logging_flush_level(), filter_level);
        for (const LogLevelC level : c_log_levels) {
            if (filter_level != LOG_LEVEL_C_OFF) {
                EXPECT_TRUE(origin_logging_should_flush(filter_level));
            } else {
                if (level >= filter_level && level != LOG_LEVEL_C_OFF) {
                    EXPECT_TRUE(origin_logging_should_flush(filter_level));
                } else {
                    EXPECT_FALSE(origin_logging_should_flush(filter_level));
                }
            }
        }
    }
}

TEST_F(RootLoggerCTest, FlushOnFailedWhenLevelInvalid)
{
    origin_logging_flush_on(LOG_LEVEL_C_TRACE);
}

TEST_F(RootLoggerCTest, FlushOnFailedWhenRootLoggerNullptr)
{
    init_root_logger(test_info_);
    origin_logging_flush_on(LOG_LEVEL_C_TRACE);
    EXPECT_EQ(origin_logging_flush_level(), LOG_LEVEL_C_TRACE);

    origin_logging_flush_on(kInvalidLevelC);
    EXPECT_EQ(origin_logging_flush_level(), LOG_LEVEL_C_TRACE);
}

TEST_F(RootLoggerCTest, ShouldFlushFalseWhenLevelInvalid)
{
    init_root_logger(test_info_);
    EXPECT_FALSE(origin_logging_should_flush(kInvalidLevelC));
}

TEST_F(RootLoggerCTest, ShouldFlushFalseWhenRootLoggerNullptr)
{
    EXPECT_FALSE(origin_logging_should_flush(kInvalidLevelC));
}

TEST_F(RootLoggerCTest, FlushLevelFailedWhenRootLoggerNullptr)
{
    EXPECT_EQ(origin_logging_flush_level(), LOG_LEVEL_C_OFF);
}

TEST_F(RootLoggerCTest, SetPattern)
{
    init_root_logger(test_info_);

    origin_logging_set_pattern("%v");
    for (uint32_t i = 0; i < 10; i++) {
        ORIGIN_LOGGING_ERROR("%u", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(RootLoggerCTest, SetPatternFailedWhenPatternNullptr)
{
    init_root_logger(test_info_);
    origin_logging_set_pattern(nullptr);
    ORIGIN_LOGGING_ERROR("test");
    EXPECT_NE("test", sink_->buffer()[0]);
}

TEST_F(RootLoggerCTest, SetPatternFailedWhenPatternEmpty)
{
    init_root_logger(test_info_);
    origin_logging_set_pattern("");
    ORIGIN_LOGGING_ERROR("test");
    EXPECT_NE("test", sink_->buffer()[0]);
}

TEST_F(RootLoggerCTest, SetPatternFailedWhenRootLoggerNullptr)
{
    origin_logging_set_pattern("%v");
}

TEST_F(RootLoggerCTest, SetFormatter)
{
    init_root_logger(test_info_);

    FormatterSt* formatter = origin_create_pattern_formatter("%v");
    origin_logging_set_formatter(formatter);
    origin_destroy_formatter(formatter);

    for (uint32_t i = 0; i < 10; i++) {
        ORIGIN_LOGGING_ERROR("%u", i);
        EXPECT_EQ(std::to_string(i), sink_->buffer()[i]);
    }
}

TEST_F(RootLoggerCTest, SetFormatterFailedWhenFormatterNullptr)
{
    init_root_logger(test_info_);
    origin_logging_set_formatter(nullptr);
    origin_logging_set_formatter(null_formatter_);
}

TEST_F(RootLoggerCTest, SetFormatterFailedWhenRootLoggerNullptr)
{
    FormatterSt* formatter = origin_create_pattern_formatter("%v");
    origin_logging_set_formatter(formatter);
    origin_destroy_formatter(formatter);
}

TEST_F(RootLoggerCTest, LogFailedWhenLevelInvalid)
{
    init_root_logger(test_info_);
    origin_logging_log(__FILE__,
                       __LINE__,
                       __FUNCTION__,
                       kInvalidLevelC,
                       "RootLoggerCTest.log_failed_when_level_invalid");
    EXPECT_EQ(sink_->buffer().size(), 0);
}

TEST_F(RootLoggerCTest, LogFailedWhenFormatNullptr)
{
    init_root_logger(test_info_);
    origin_logging_log(__FILE__, __LINE__, __FUNCTION__, LOG_LEVEL_C_ERROR, nullptr);
    EXPECT_EQ(sink_->buffer().size(), 0);
}

TEST_F(RootLoggerCTest, LogFailedWhenRootLoggerNullptr)
{
    origin_logging_log(
        __FILE__, __LINE__, __FUNCTION__, LOG_LEVEL_C_ERROR, "log_failed_when_root_logger_nullptr");
}

TEST_F(RootLoggerCTest, FlushFailedWhenRootLoggerNullptr)
{
    origin_logging_flush();
}

TEST_F(RootLoggerCTest, LevelNamesWhenLevelInvalid)
{
    EXPECT_STREQ(origin_log_level_full_name(kInvalidLevelC), "UNKNOWN");
    EXPECT_STREQ(origin_log_level_abbr_name(kInvalidLevelC), "UNK");
}

TEST_F(RootLoggerCTest, SetLevelAllFailedWhenLevelInvalid)
{
    init_root_logger(test_info_);
    const LogLevelC level = origin_logging_level();
    EXPECT_NO_THROW(origin_logging_set_level_all(kInvalidLevelC));
    EXPECT_EQ(origin_logging_level(), level);
}

TEST_F(RootLoggerCTest, FlushOnAllFailedWhenLevelInvalid)
{
    init_root_logger(test_info_);
    const LogLevelC level = origin_logging_flush_level();
    EXPECT_NO_THROW(origin_logging_flush_on_all(kInvalidLevelC));
    EXPECT_EQ(origin_logging_flush_level(), level);
}
}  // namespace logging_test
