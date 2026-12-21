/**
 * @file test_async_logger.cpp
 * @brief test_async_logger 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <format>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "origin/common/debug/debug_logger.h"

#include "origin/date_time/date_time.h"

#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/async_logger.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/logging.hpp"
#include "origin/logging/sinks/sink.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

using namespace logging_test;
using namespace origin::date_time;
using namespace origin::logging;

namespace logging_test {

class TestAsyncLogger : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};

protected:
    void wait_flush_complete(uint32_t expected_count) const;
    void wait_log_complete(uint32_t expected_count) const;
    void init_logger(const testing::TestInfo* test_info,
                     uint32_t capacity = 1024,
                     uint32_t thread_cnt = 1);

    std::shared_ptr<Logger> logger_;
    std::shared_ptr<LogContentBufferSink> sink_ = std::make_shared<LogContentBufferSink>(2048);
    // 默认单消费者池：单 worker 严格 FIFO，flush 在顺序上确定，flush 类用例可直接断言。
    // 多消费者时 flush 只保证日志最终会被处理，不保证返回即落地（LOGGING-015，与
    // spdlog thread_pool 同源的已知行为）；需要覆盖该路径时显式传 thread_cnt。
    std::shared_ptr<TaskPool> task_pool_ = create_task_pool();
    const uint32_t interval_ = 1;
    const uint32_t max_wait_time_ms_ = 5000;
};

void TestAsyncLogger::init_logger(const testing::TestInfo* test_info,
                                  uint32_t capacity,
                                  uint32_t thread_cnt)
{
    task_pool_ = create_task_pool(capacity, thread_cnt);
    const std::string name = get_logger_name(test_info);
    logger_ = std::make_shared<AsyncLogger>(name, sink_, task_pool_);
    logger_->set_level(LogLevel::Trace);
}

void TestAsyncLogger::wait_log_complete(uint32_t expected_count) const
{
    uint32_t waited_time_ms = 0;
    while (sink_->buffer().size() < expected_count) {
        sleep_ms(interval_);
        waited_time_ms += interval_;
        if (waited_time_ms >= max_wait_time_ms_) {
            ORIGIN_DEBUG_ERR("Wait log finish. Timeout: {}, expected: {}, disk: {}, buffer: {}.",
                             waited_time_ms,
                             expected_count,
                             sink_->disk().size(),
                             sink_->buffer().size());
            FAIL();
        }
    }
}

void TestAsyncLogger::wait_flush_complete(uint32_t expected_count) const
{
    uint32_t waited_time_ms = 0;
    while (sink_->disk().size() < expected_count) {
        sleep_ms(interval_);
        waited_time_ms += interval_;
        if (waited_time_ms >= max_wait_time_ms_) {
            ORIGIN_DEBUG_ERR("Wait flush finish. Timeout: {}, expected: {}, disk: {}, buffer: {}.",
                             waited_time_ms,
                             expected_count,
                             sink_->disk().size(),
                             sink_->buffer().size());
            FAIL();
        }
    }
}

TEST_F(TestAsyncLogger, create_single_sink)
{
    const std::string name = get_logger_name(test_info_);
    logger_ = std::make_shared<AsyncLogger>(name, sink_, task_pool_);
    EXPECT_EQ(sink_.use_count(), 2);
    EXPECT_EQ(logger_->name(), name);
    EXPECT_EQ(logger_->sinks().size(), 1);
    auto* sink_ptr = reinterpret_cast<LogContentBufferSink*>(logger_->sinks()[0].get());
    EXPECT_EQ(sink_ptr->buffer().size(), 0);
}

TEST_F(TestAsyncLogger, create_initializer_list)
{
    const std::string name = get_logger_name(test_info_);
    auto sinks = std::initializer_list<std::shared_ptr<Sink>>{sink_, sink_, sink_};
    logger_ = std::make_shared<AsyncLogger>(name, sinks, task_pool_);
    EXPECT_EQ(logger_->name(), name);
    EXPECT_EQ(logger_->sinks().size(), sinks.size());
    EXPECT_EQ(sink_.use_count(), 2 * sinks.size() + 1);
}

TEST_F(TestAsyncLogger, create_vector)
{
    const std::string name = get_logger_name(test_info_);
    auto sinks = std::vector<std::shared_ptr<Sink>>{sink_, sink_};
    sinks.push_back(sink_);
    logger_ = std::make_shared<AsyncLogger>(name, sinks, task_pool_);
    EXPECT_EQ(logger_->name(), name);
    EXPECT_EQ(logger_->sinks().size(), sinks.size());
    EXPECT_EQ(sink_.use_count(), 2 * sinks.size() + 1);
}

TEST_F(TestAsyncLogger, create_failed_when_name_empty)
{
    EXPECT_THROW(logger_ = std::make_shared<AsyncLogger>("", sink_, task_pool_),
                 std::invalid_argument);
}

TEST_F(TestAsyncLogger, create_failed_when_sink_nullptr)
{
    const std::string name = get_logger_name(test_info_);
    EXPECT_THROW(logger_ = std::make_shared<AsyncLogger>(name, nullptr, task_pool_),
                 std::invalid_argument);
    auto sink_vector = std::vector<std::shared_ptr<Sink>>{sink_, nullptr};
    EXPECT_THROW(logger_ = std::make_shared<AsyncLogger>(name, sink_vector, task_pool_),
                 std::invalid_argument);
    auto sink_list = std::initializer_list<std::shared_ptr<Sink>>{nullptr};
    EXPECT_THROW(logger_ = std::make_shared<AsyncLogger>(name, sink_list, task_pool_),
                 std::invalid_argument);
}

TEST_F(TestAsyncLogger, create_failed_when_sinks_empty)
{
    const std::string name = get_logger_name(test_info_);
    auto sink_vector = std::vector<std::shared_ptr<Sink>>();
    EXPECT_THROW(logger_ = std::make_shared<AsyncLogger>(name, sink_vector, task_pool_),
                 std::invalid_argument);

    auto sink_list = std::vector<std::shared_ptr<Sink>>();
    EXPECT_THROW(logger_ = std::make_shared<AsyncLogger>(name, sink_list, task_pool_),
                 std::invalid_argument);
}

TEST_F(TestAsyncLogger, create_failed_when_task_pool_not_registered)
{
    const std::string name = get_logger_name(test_info_);
    EXPECT_THROW(logger_ = std::make_shared<AsyncLogger>(name, sink_), std::runtime_error);
}

TEST_F(TestAsyncLogger, create_failed_when_task_pool_nullptr)
{
    const std::string name = get_logger_name(test_info_);
    task_pool_.reset();
    EXPECT_THROW(logger_ = std::make_shared<AsyncLogger>(name, sink_, task_pool_),
                 std::invalid_argument);
}

TEST_F(TestAsyncLogger, log_filter)
{
    init_logger(test_info_);

    for (const auto filter_level : log_levels) {
        sink_->clear();
        logger_->set_level(filter_level);

        for (const auto log_level : log_levels) {
            logger_->log(LOG_SRC_LOCAL,
                         log_level,
                         "fileLevel: {}, logLevel: {}.",
                         log_level_full_name(filter_level),
                         log_level_full_name(log_level));
            sleep_ms(1);
        }

        if (filter_level != LogLevel::Off) {
            wait_log_complete(static_cast<uint32_t>(diff_log_level(LogLevel::Fatal, filter_level)) +
                              1);
            EXPECT_EQ(sink_->buffer().size(), diff_log_level(LogLevel::Fatal, filter_level) + 1)
                << log_level_full_name(filter_level);
        } else {
            EXPECT_EQ(sink_->buffer().size(), 0);
        }
    }
}

TEST_F(TestAsyncLogger, log_flush)
{
    init_logger(test_info_);

    constexpr uint32_t kLogCount = 100;
    for (uint32_t i = 0; i < kLogCount; ++i) {
        logger_->error(LOG_SRC_LOCAL, "{}", i);
        sleep_ms(1);
    }

    logger_->flush();

    wait_flush_complete(kLogCount);
}

TEST_F(TestAsyncLogger, log_flush_on)
{
    init_logger(test_info_);

    for (const auto flush_level : log_levels) {
        // 设置刷新等级
        logger_->flush_on(flush_level);
        for (uint32_t i = 0; i < log_levels.size(); ++i) {
            const LogLevel level = log_levels[i];
            if (level == LogLevel::Off) {
                break;
            }
            std::string const log_msg = std::format("FlushLevel: {}, Level: {}.",
                                                    log_level_full_name(flush_level),
                                                    log_level_full_name(level));
            logger_->log(LOG_SRC_LOCAL, level, log_msg);
            if (!logger_->should_flush(level)) {
                EXPECT_LE(sink_->buffer().size(), i + 1);
                EXPECT_EQ(sink_->disk().size(), 0);
            } else {
                wait_flush_complete(i + 1);
                EXPECT_EQ(sink_->buffer().size(), 0);
                EXPECT_EQ(sink_->disk().size(), i + 1) << log_msg;
            }
            sleep_ms(1);
        }
        sink_->clear();
    }
}

TEST_F(TestAsyncLogger, log_function)
{
    init_logger(test_info_);
    constexpr uint32_t kLogCount = 50;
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
        sleep_ms(1);
    }

    wait_log_complete(kLogCount * static_cast<uint32_t>(log_levels.size() - 1) * 4);
}

TEST_F(TestAsyncLogger, log_after_task_pool_destroyed_falls_back_sync)
{
    init_logger(test_info_);
    task_pool_.reset();

    logger_->log(LOG_SRC_LOCAL, LogLevel::Info, "fallback");

    EXPECT_EQ(sink_->buffer().size(), 1);
}

TEST_F(TestAsyncLogger, log_reaches_sink_with_multi_worker)
{
    init_logger(test_info_, 1024, 3);
    constexpr uint32_t kLogCount = 200;
    for (uint32_t i = 0; i < kLogCount; ++i) {
        logger_->error(LOG_SRC_LOCAL, "{}", i);
    }

    // 多消费者只保证日志最终会被处理，不保证 flush 的顺序语义（LOGGING-015），
    // 这里只验证不丢日志。
    wait_log_complete(kLogCount);
}

}  // namespace logging_test
