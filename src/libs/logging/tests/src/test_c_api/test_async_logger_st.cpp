/**
 * @file test_async_logger_st.cpp
 * @brief test_async_logger_st 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <format>
#include <memory>
#include <string>
#include <vector>

#include "origin/common/debug/debug_logger.h"

#include "origin/date_time/date_time.h"

#include "origin/logging/c/logging_c.h"
#include "origin/logging/log_level.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

using namespace origin::logging;
using namespace origin::date_time;

namespace logging_test {

class TestAsyncLoggerSt : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;
    void wait_flush_complete(uint32_t expected_count) const;
    void wait_log_complete(uint32_t expected_count) const;
    void init_logger(const testing::TestInfo* test_info);

protected:
    std::shared_ptr<LogContentBufferSink> sink_ = std::make_shared<LogContentBufferSink>();
    LoggerSt* logger_st_ = nullptr;
    SinkSt* sink_st_ = create_mock_sink_st(sink_);
    TaskPoolSt* task_pool_st_ = origin_create_task_pool(1024, 3);
    SinkSt* sinks_[1] = {sink_st_};
};

void TestAsyncLoggerSt::SetUp()
{
    sink_->set_pattern("%v");
    sink_->set_level(LogLevel::Trace);
    sink_->enable_debug_info(false);
}

void TestAsyncLoggerSt::TearDown()
{
    destroy_mock_sink_st(sink_st_);
    origin_destroy_logger(logger_st_);
    origin_destroy_task_pool(task_pool_st_);
}

void TestAsyncLoggerSt::init_logger(const testing::TestInfo* test_info)
{
    const std::string name = get_logger_name(test_info);
    logger_st_ = origin_create_async_logger(name.c_str(), sinks_, 1, task_pool_st_);
    ASSERT_NE(logger_st_, nullptr);
}

void TestAsyncLoggerSt::wait_log_complete(uint32_t expected_count) const
{
    uint32_t waited_time_ms = 0;
    while (sink_->buffer().size() < expected_count) {
        constexpr uint32_t kInterval = 10;
        sleep_ms(1);
        waited_time_ms += kInterval;
        if (constexpr uint32_t kMaxWaitTimeMs = 5000; waited_time_ms >= kMaxWaitTimeMs) {
            ORIGIN_DEBUG_ERR("Wait log finish. Timeout: {}, expected: {}, disk: {}, buffer: {}.",
                             waited_time_ms,
                             expected_count,
                             sink_->disk().size(),
                             sink_->buffer().size());
            FAIL();
        }
    }
}

void TestAsyncLoggerSt::wait_flush_complete(uint32_t expected_count) const
{
    uint32_t waited_time_ms = 0;
    while (sink_->disk().size() < expected_count) {
        constexpr uint32_t kInterval = 10;
        sleep_ms(kInterval);
        waited_time_ms += kInterval;
        if (constexpr uint32_t kMaxWaitTimeMs = 5000; waited_time_ms >= kMaxWaitTimeMs) {
            ORIGIN_DEBUG_ERR("Wait flush finish. Timeout: {}, expected: {}, disk: {}, buffer: {}.",
                             waited_time_ms,
                             expected_count,
                             sink_->disk().size(),
                             sink_->buffer().size());
            FAIL();
        }
    }
}

TEST_F(TestAsyncLoggerSt, create_failed_when_param_invalid)
{
    const std::string name = get_logger_name(test_info_);
    logger_st_ = origin_create_async_logger(nullptr, sinks_, 1, task_pool_st_);
    EXPECT_EQ(logger_st_, nullptr);
    logger_st_ = origin_create_async_logger("", sinks_, 1, task_pool_st_);
    EXPECT_EQ(logger_st_, nullptr);
    logger_st_ = origin_create_async_logger(name.c_str(), nullptr, 1, task_pool_st_);
    EXPECT_EQ(logger_st_, nullptr);
    logger_st_ = origin_create_async_logger(name.c_str(), sinks_, 0, task_pool_st_);
    EXPECT_EQ(logger_st_, nullptr);
    logger_st_ = origin_create_async_logger(name.c_str(), sinks_, 1, nullptr);
    EXPECT_EQ(logger_st_, nullptr);
    sinks_[0] = nullptr;
    logger_st_ = origin_create_async_logger(name.c_str(), sinks_, 1, task_pool_st_);
    EXPECT_EQ(logger_st_, nullptr);
}

TEST_F(TestAsyncLoggerSt, create_single_sink)
{
    const std::string name = get_logger_name(test_info_);

    logger_st_ = origin_create_async_logger(name.c_str(), sinks_, 1, task_pool_st_);
    ASSERT_NE(logger_st_, nullptr);
    EXPECT_EQ(sink_.use_count(), 3);
    EXPECT_EQ(origin_logger_name(logger_st_), name);
    EXPECT_EQ(sink_->buffer().size(), 0);
}

TEST_F(TestAsyncLoggerSt, create_multi_sinks)
{
    const std::string name = get_logger_name(test_info_);
    constexpr uint32_t kSinkCnt = 3;
    SinkSt* sinks[kSinkCnt] = {};
    for (SinkSt*& sink : sinks) {
        sink = sink_st_;
    }
    logger_st_ = origin_create_async_logger(name.c_str(), sinks, kSinkCnt, task_pool_st_);
    EXPECT_EQ(origin_logger_name(logger_st_), name);
    EXPECT_EQ(sink_.use_count(), kSinkCnt + 2);
}

TEST_F(TestAsyncLoggerSt, create_by_root_task_pool)
{
    origin_logging_set_root_task_pool(task_pool_st_);
    const std::string name = get_logger_name(test_info_);
    logger_st_ = origin_create_async_logger(name.c_str(), sinks_, 1, nullptr);
    ASSERT_NE(logger_st_, nullptr);
    EXPECT_EQ(sink_.use_count(), 3);
    EXPECT_EQ(origin_logger_name(logger_st_), name);
    EXPECT_EQ(sink_->buffer().size(), 0);
    origin_logging_shutdown();
}

TEST_F(TestAsyncLoggerSt, log_filter)
{
    init_logger(test_info_);

    for (const LogLevelC filter_level : c_log_levels) {
        sink_->clear();
        origin_logger_set_level(logger_st_, filter_level);

        for (const LogLevelC log_level : c_log_levels) {
            ORIGIN_LOGGER_LOG(logger_st_,
                              log_level,
                              "FilterLevel: [%s], Level: [%s].",
                              origin_log_level_full_name(filter_level),
                              origin_log_level_full_name(log_level));
            sleep_ms(1);
        }

        if (filter_level != LOG_LEVEL_C_OFF) {
            uint32_t const expect_size = LOG_LEVEL_C_FATAL - filter_level + 1;
            wait_log_complete(expect_size);
            EXPECT_EQ(sink_->buffer().size(), expect_size)
                << origin_log_level_full_name(filter_level);
        } else {
            EXPECT_EQ(sink_->buffer().size(), 0);
        }
    }
}

TEST_F(TestAsyncLoggerSt, log_flush)
{
    init_logger(test_info_);

    constexpr uint32_t kLogCount = 100;
    for (uint32_t i = 0; i < kLogCount; ++i) {
        ORIGIN_LOGGER_ERROR(logger_st_, "%u", i);
        sleep_ms(1);
    }

    origin_logger_flush(logger_st_);
    wait_flush_complete(kLogCount);
}

TEST_F(TestAsyncLoggerSt, log_flush_on)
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
            std::string const log_content = std::format("FlushLevel: [{}], Level: [{}].",
                                                        origin_log_level_full_name(flush_level),
                                                        origin_log_level_full_name(level));
            ORIGIN_LOGGER_LOG(logger_st_, level, "%s", log_content.c_str());

            if (!origin_logger_should_flush(logger_st_, level)) {
                EXPECT_LE(sink_->buffer().size(), i + 1);
                EXPECT_EQ(sink_->disk().size(), 0);
            } else {
                wait_flush_complete(i + 1);
                EXPECT_EQ(sink_->buffer().size(), 0);
                EXPECT_EQ(sink_->disk().size(), i + 1) << log_content;
            }
            sleep_ms(1);
        }
        sink_->clear();
    }
}

TEST_F(TestAsyncLoggerSt, log_macros)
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

    constexpr auto kExpectCnt = kLogCount * (LOG_LEVEL_C_FATAL - LOG_LEVEL_C_TRACE + 1);
    wait_log_complete(kExpectCnt);
    EXPECT_EQ(sink_->buffer().size(), kExpectCnt);
    EXPECT_EQ(sink_->disk().size(), 0);

    origin_logger_flush(logger_st_);
    wait_flush_complete(kExpectCnt);
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kExpectCnt);
}

}  // namespace logging_test
