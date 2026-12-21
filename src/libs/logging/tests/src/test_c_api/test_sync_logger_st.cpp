/**
 * @file test_sync_logger_st.cpp
 * @brief test_sync_logger_st 测试。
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

class TestSyncLoggerSt : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;
    void init_logger(const testing::TestInfo* test_info);

    std::shared_ptr<LogContentBufferSink> sink_ = std::make_shared<LogContentBufferSink>();
    LoggerSt* logger_st_ = nullptr;
    SinkSt* sink_st_ = create_mock_sink_st(sink_);
    SinkSt const* sinks_[1] = {sink_st_};
};

void TestSyncLoggerSt::SetUp()
{
    sink_->set_pattern("%v");
    sink_->set_level(LogLevel::Trace);
    sink_->enable_debug_info(false);
}

void TestSyncLoggerSt::TearDown()
{
    destroy_mock_sink_st(sink_st_);
    origin_destroy_logger(logger_st_);
}

void TestSyncLoggerSt::init_logger(const testing::TestInfo* test_info)
{
    const std::string name = get_logger_name(test_info);
    logger_st_ = origin_create_sync_logger(name.c_str(), sinks_, 1);
    ASSERT_NE(logger_st_, nullptr);
}

TEST_F(TestSyncLoggerSt, create_failed_when_param_invalid)
{
    const std::string name = get_logger_name(test_info_);
    logger_st_ = origin_create_sync_logger(nullptr, sinks_, 1);
    EXPECT_EQ(logger_st_, nullptr);
    logger_st_ = origin_create_sync_logger("", sinks_, 1);
    EXPECT_EQ(logger_st_, nullptr);
    logger_st_ = origin_create_sync_logger(name.c_str(), nullptr, 1);
    EXPECT_EQ(logger_st_, nullptr);
    logger_st_ = origin_create_sync_logger(name.c_str(), sinks_, 0);
    EXPECT_EQ(logger_st_, nullptr);
    sinks_[0] = nullptr;
    logger_st_ = origin_create_sync_logger(name.c_str(), sinks_, 1);
    EXPECT_EQ(logger_st_, nullptr);
}

TEST_F(TestSyncLoggerSt, create_single_sink)
{
    const std::string name = get_logger_name(test_info_);
    logger_st_ = origin_create_sync_logger(name.c_str(), sinks_, 1);
    ASSERT_NE(logger_st_, nullptr);

    EXPECT_EQ(sink_.use_count(), 3);
    EXPECT_EQ(origin_logger_name(logger_st_), name);
    EXPECT_EQ(sink_->buffer().size(), 0);
}

TEST_F(TestSyncLoggerSt, create_multi_sinks)
{
    const std::string name = get_logger_name(test_info_);
    constexpr uint32_t kSinkCnt = 3;
    SinkSt* sinks[kSinkCnt] = {};
    for (auto& sink : sinks) {
        sink = sink_st_;
    }
    logger_st_ = origin_create_sync_logger(name.c_str(), sinks, kSinkCnt);
    ASSERT_NE(logger_st_, nullptr);
    EXPECT_EQ(origin_logger_name(logger_st_), name);
    EXPECT_EQ(sink_.use_count(), kSinkCnt + 2);
}

TEST_F(TestSyncLoggerSt, log_filter)
{
    init_logger(test_info_);
    for (const LogLevelC filter_level : c_log_levels) {
        origin_logger_set_level(logger_st_, filter_level);
        for (const LogLevelC log_level : c_log_levels) {
            ORIGIN_LOGGER_LOG(logger_st_,
                              log_level,
                              "FilterLevel: [%s], Level: [%s].",
                              origin_log_level_full_name(filter_level),
                              origin_log_level_full_name(log_level));
        }
        if (filter_level != LOG_LEVEL_C_OFF) {
            EXPECT_EQ(sink_->buffer().size(),
                      LOG_LEVEL_C_FATAL - origin_logger_level(logger_st_) + 1);
        } else {
            EXPECT_EQ(sink_->buffer().size(), 0);
        }
        sink_->clear();
    }
}

TEST_F(TestSyncLoggerSt, log_flush)
{
    init_logger(test_info_);

    constexpr uint32_t kMaxItemCnt = 100;
    for (uint32_t i = 0; i < kMaxItemCnt; ++i) {
        ORIGIN_LOGGER_ERROR(logger_st_, "test log: %u", i);
        EXPECT_EQ(sink_->buffer().size(), i + 1);
        EXPECT_EQ(sink_->disk().size(), 0);
    }
    origin_logger_flush(logger_st_);
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kMaxItemCnt);
}

TEST_F(TestSyncLoggerSt, log_flush_on)
{
    init_logger(test_info_);

    origin_logger_set_level(logger_st_, LOG_LEVEL_C_TRACE);

    for (const LogLevelC flush_level : c_log_levels) {
        // 设置刷新等级
        origin_logger_flush_on(logger_st_, flush_level);
        for (uint32_t i = 0; i < c_log_levels.size(); ++i) {
            const LogLevelC level = c_log_levels[i];
            if (level == LOG_LEVEL_C_OFF) {
                break;
            }
            ORIGIN_LOGGER_LOG(logger_st_,
                              level,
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

TEST_F(TestSyncLoggerSt, log_macros)
{
    init_logger(test_info_);

    origin_logger_set_level(logger_st_, LOG_LEVEL_C_TRACE);

    constexpr uint32_t kLogCount = 100;
    for (uint32_t i = 0; i < kLogCount; ++i) {
        ORIGIN_LOGGER_TRACE(
            logger_st_, "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_TRACE), i);
        ORIGIN_LOGGER_DEBUG(
            logger_st_, "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_DEBUG), i);
        ORIGIN_LOGGER_INFO(
            logger_st_, "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_INFO), i);
        ORIGIN_LOGGER_WARN(
            logger_st_, "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_WARN), i);
        ORIGIN_LOGGER_ERROR(
            logger_st_, "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_ERROR), i);

        ORIGIN_LOGGER_FATAL(
            logger_st_, "Level: [%s], idx: %u", origin_log_level_full_name(LOG_LEVEL_C_FATAL), i);
    }

    sink_->flush();
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kLogCount * (log_levels.size() - 1));
}

}  // namespace logging_test
