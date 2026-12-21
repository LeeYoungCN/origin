/**
 * @file test_sync_logger.cpp
 * @brief test_sync_logger 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/sync_logger.hpp"
#include "origin/logging/sinks/sink.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

using namespace logging_test;
using namespace origin::logging;

namespace logging_test {

class TestSyncLogger : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};

    void init_logger(const testing::TestInfo* test_info);
    std::shared_ptr<SyncLogger> logger_;
    std::shared_ptr<LogContentBufferSink> sink_ = std::make_shared<LogContentBufferSink>();
};

void TestSyncLogger::init_logger(const testing::TestInfo* test_info)
{
    const std::string name = get_logger_name(test_info);
    logger_ = std::make_shared<SyncLogger>(name, sink_);
}

TEST_F(TestSyncLogger, create_single_sink)
{
    const std::string name = get_logger_name(test_info_);
    logger_ = std::make_shared<SyncLogger>(name, sink_);
    EXPECT_EQ(sink_.use_count(), 2);
    EXPECT_EQ(logger_->name(), name);
    EXPECT_EQ(logger_->sinks().size(), 1);
    auto* sink_ptr = reinterpret_cast<LogContentBufferSink*>(logger_->sinks()[0].get());
    EXPECT_EQ(sink_ptr->buffer().size(), 0);
}

TEST_F(TestSyncLogger, create_initializer_list)
{
    const std::string name = get_logger_name(test_info_);
    auto sinks = std::initializer_list<std::shared_ptr<Sink>>{sink_, sink_, sink_};
    logger_ = std::make_shared<SyncLogger>(name, sinks);
    EXPECT_EQ(logger_->name(), name);
    EXPECT_EQ(logger_->sinks().size(), sinks.size());
    EXPECT_EQ(sink_.use_count(), 2 * sinks.size() + 1);
}

TEST_F(TestSyncLogger, create_vector)
{
    const std::string name = get_logger_name(test_info_);
    auto sinks = std::vector<std::shared_ptr<Sink>>{sink_, sink_, sink_};
    logger_ = std::make_shared<SyncLogger>(name, sinks);
    EXPECT_EQ(logger_->name(), name);
    EXPECT_EQ(logger_->sinks().size(), sinks.size());
    EXPECT_EQ(sink_.use_count(), 2 * sinks.size() + 1);
}

TEST_F(TestSyncLogger, create_failed_when_name_empty)
{
    EXPECT_THROW(logger_ = std::make_shared<SyncLogger>("", sink_), std::invalid_argument);
}

TEST_F(TestSyncLogger, create_failed_when_sink_nullptr)
{
    const std::string name = get_logger_name(test_info_);
    EXPECT_THROW(logger_ = std::make_shared<SyncLogger>(name, nullptr), std::invalid_argument);
    auto sink_vector = std::vector<std::shared_ptr<Sink>>{sink_, nullptr};
    EXPECT_THROW(logger_ = std::make_shared<SyncLogger>(name, sink_vector), std::invalid_argument);
    auto sink_list = std::initializer_list<std::shared_ptr<Sink>>{nullptr};
    EXPECT_THROW(logger_ = std::make_shared<SyncLogger>(name, sink_list), std::invalid_argument);
}

TEST_F(TestSyncLogger, create_failed_when_sinks_empty)
{
    const std::string name = get_logger_name(test_info_);
    auto sink_vector = std::vector<std::shared_ptr<Sink>>();
    EXPECT_THROW(logger_ = std::make_shared<SyncLogger>(name, sink_vector), std::invalid_argument);

    auto sink_list = std::vector<std::shared_ptr<Sink>>();
    EXPECT_THROW(logger_ = std::make_shared<SyncLogger>(name, sink_list), std::invalid_argument);
}

TEST_F(TestSyncLogger, log_level_filter)
{
    init_logger(test_info_);
    sink_->set_level(LogLevel::Trace);
    for (const LogLevel filter_level : log_levels) {
        logger_->set_level(filter_level);
        for (const LogLevel log_level : log_levels) {
            logger_->log(LOG_SRC_LOCAL, log_level, "test");
        }
        if (filter_level != LogLevel::Off) {
            EXPECT_EQ(sink_->buffer().size(), diff_log_level(LogLevel::Fatal, logger_->level()) + 1)
                << log_level_full_name(filter_level);
        } else {
            EXPECT_EQ(sink_->buffer().size(), 0);
        }
        sink_->clear();
    }
}

TEST_F(TestSyncLogger, flush_level_filter)
{
    init_logger(test_info_);
    sink_->set_level(LogLevel::Trace);
    logger_->set_level(LogLevel::Trace);

    for (const LogLevel flush_level : log_levels) {
        // 设置刷新等级
        logger_->flush_on(flush_level);
        for (uint32_t i = 0; i < log_levels.size(); ++i) {
            const LogLevel level = log_levels[i];
            if (level == LogLevel::Off) {
                break;
            }
            logger_->log(LOG_SRC_LOCAL, level, "{}", i);
            if (!logger_->should_flush(level)) {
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

TEST_F(TestSyncLogger, log_flush)
{
    init_logger(test_info_);
    sink_->set_level(LogLevel::Trace);
    constexpr uint32_t kMaxItemCnt = 100;
    for (uint32_t i = 0; i < kMaxItemCnt; ++i) {
        logger_->error(LOG_SRC_LOCAL, "{}", i);
        EXPECT_EQ(sink_->buffer().size(), i + 1);
        EXPECT_EQ(sink_->disk().size(), 0);
    }
    logger_->flush();
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kMaxItemCnt);
}

TEST_F(TestSyncLogger, log_function)
{
    init_logger(test_info_);
    sink_->set_level(LogLevel::Trace);
    logger_->set_level(LogLevel::Trace);
    constexpr uint32_t kLogCount = 100;
    for (uint32_t i = 0; i < kLogCount; ++i) {
        // trace
        logger_->trace(LOG_SRC_LOCAL, "{}", i);
        logger_->trace("{}", i);
        logger_->trace(LOG_SRC_LOCAL, "{}", i);
        logger_->trace("{}", i);
        // debug
        logger_->debug(LOG_SRC_LOCAL, "{}", i);
        logger_->debug("{}", i);
        logger_->debug(LOG_SRC_LOCAL, "{}", i);
        logger_->debug("{}", i);
        // info
        logger_->info(LOG_SRC_LOCAL, "{}", i);
        logger_->info("{}", i);
        logger_->info(LOG_SRC_LOCAL, "{}", i);
        logger_->info("{}", i);
        // warn
        logger_->warn(LOG_SRC_LOCAL, "{}", i);
        logger_->warn("{}", i);
        logger_->warn(LOG_SRC_LOCAL, "{}", i);
        logger_->warn("{}", i);
        // error
        logger_->warn(LOG_SRC_LOCAL, "{}", i);
        logger_->warn("{}", i);
        logger_->warn(LOG_SRC_LOCAL, "{}", i);
        logger_->warn("{}", i);
        // fatal
        logger_->fatal(LOG_SRC_LOCAL, "{}", i);
        logger_->fatal("{}", i);
        logger_->fatal(LOG_SRC_LOCAL, "{}", i);
        logger_->fatal("{}", i);
    }

    sink_->flush();
    EXPECT_EQ(sink_->buffer().size(), 0);
    EXPECT_EQ(sink_->disk().size(), kLogCount * (log_levels.size() - 1) * 4);
}

}  // namespace logging_test
