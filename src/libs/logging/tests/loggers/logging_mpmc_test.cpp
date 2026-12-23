/**
 * @file logging_mpmc_test.cpp
 * @brief logging_mpmc_test 测试。
 */
#include "gtest/gtest.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/types/thread_types.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"
#include "origin/thread/thread.h"

#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/async_logger.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/loggers/sync_logger.hpp"
#include "origin/logging/logging.hpp"
#include "origin/logging/sinks/basic_file_sink.hpp"
#include "origin/logging/sinks/sink.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/tid_msg_map_sink.hpp"

using namespace logging_test;
using namespace origin::logging;
using namespace origin::thread;
using namespace origin::date_time;
using namespace origin::filesystem;

namespace {
constexpr auto kTestLogLevel = LogLevel::Error;

LogSource test_log_src = {__FILE__, __LINE__, "function"};
}  // namespace

namespace logging_test {
class LoggingMPMCTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;

    void run_test(uint32_t producer_cnt, uint32_t log_cnt);
    void producer_loop(uint32_t idx, uint32_t producer_cnt, uint32_t log_cnt);
    void init_logger(const testing::TestInfo* test_info, uint32_t consumer_cnt);
    static std::string format_log_msg(uint32_t producer_idx, uint32_t msg_idx);
    void wait_flush_complete(uint32_t producer_cnt,
                             uint32_t log_cnt,
                             uint32_t interval_ms,
                             uint32_t max_wait_time_ms) const;

    std::string dir_ = get_log_dir();
    std::shared_ptr<Logger> logger_;
    std::shared_ptr<TidMsgMapSink> sink_ = std::make_shared<TidMsgMapSink>();
    std::shared_ptr<TaskPool> task_pool_;
    std::vector<ThreadId> tids_;
    std::mutex tids_lock_;
    std::vector<std::thread> threads_;
};

void LoggingMPMCTest::SetUp()
{
    (void)delete_directory(dir_);
    EXPECT_FALSE(is_directory(dir_));
    sink_->set_level(LogLevel::Trace);
    sink_->enable_debug_info(false);
}

void LoggingMPMCTest::TearDown()
{
    logger_.reset();
    task_pool_.reset();
    (void)delete_directory(dir_);
    EXPECT_FALSE(is_directory(dir_));
}

std::string LoggingMPMCTest::format_log_msg(uint32_t producer_idx, uint32_t msg_idx)
{
    return std::format("Producer {}: {:04}.", producer_idx, msg_idx);
}

void LoggingMPMCTest::producer_loop(uint32_t idx, uint32_t producer_cnt, uint32_t log_cnt)
{
    {
        const std::lock_guard lock(tids_lock_);
        tids_[idx] = get_curr_thread_id();
    }
    ORIGIN_DEBUG_DBG("Producer start. [{}/{}]", idx, producer_cnt);
    for (uint32_t i = 0; i < log_cnt; i++) {
        logger_->log(test_log_src, kTestLogLevel, format_log_msg(idx, i));
    }
    ORIGIN_DEBUG_DBG("Producer stop. [{}/{}]", idx, producer_cnt);
}

void LoggingMPMCTest::run_test(uint32_t producer_cnt, uint32_t log_cnt)
{
    tids_ = std::vector<ThreadId>(producer_cnt);
    for (uint32_t i = 0; i < producer_cnt; i++) {
        threads_.emplace_back(&LoggingMPMCTest::producer_loop, this, i, producer_cnt, log_cnt);
    }

    for (auto& thread : threads_) {
        thread.join();
    }

    wait_flush_complete(producer_cnt, log_cnt, 10, 500);

    EXPECT_EQ(sink_->buffer().size(), producer_cnt);
    for (uint32_t idx = 0; idx < producer_cnt; idx++) {
        const auto tid = tids_[idx];
        EXPECT_NE(sink_->buffer().count(tid), 0) << "idx: " << idx << ", tid: " << tid;
        std::vector<LogMsg> log_msgs = sink_->buffer().at(tid);
        EXPECT_EQ(log_msgs.size(), log_cnt);
        std::sort(log_msgs.begin(), log_msgs.end(), [](const LogMsg& a, const LogMsg& b) {
            return a.data < b.data;
        });
        for (uint32_t i = 0; i < log_cnt; i++) {
            const LogMsg& log_msg = log_msgs.at(i);
            EXPECT_EQ(log_msg.thread_id, tid);
            EXPECT_EQ(log_msg.data, format_log_msg(idx, i));
            EXPECT_EQ(log_msg.logger_name, logger_->name());
            EXPECT_EQ(log_msg.level, kTestLogLevel);
            EXPECT_EQ(log_msg.source.file, test_log_src.file);
            EXPECT_EQ(log_msg.source.line, test_log_src.line);
            EXPECT_EQ(log_msg.source.func, test_log_src.func);
        }
    }
}

void LoggingMPMCTest::wait_flush_complete(uint32_t producer_cnt,
                                          uint32_t log_cnt,
                                          uint32_t interval_ms,
                                          uint32_t max_wait_time_ms) const
{
    auto is_flush_complete = [&]() -> bool {
        if (sink_->buffer().size() < producer_cnt) {
            return false;
        }
        return std::ranges::all_of(sink_->buffer(), [log_cnt](const auto& entry) {
            return entry.second.size() >= log_cnt;
        });
    };

    uint32_t waited_time_ms = 0;
    while (!is_flush_complete()) {
        sleep_ms(interval_ms);
        waited_time_ms += interval_ms;
        if (max_wait_time_ms > 0 && waited_time_ms >= max_wait_time_ms) {
            ORIGIN_DEBUG_ERROR("Wait flush complete timeout. waited: {}ms, max: {}ms.",
                               waited_time_ms,
                               max_wait_time_ms);
            break;
        }
    }
}

void LoggingMPMCTest::init_logger(const testing::TestInfo* test_info, uint32_t consumer_cnt)
{
    const std::string name = get_logger_name(test_info);
    const std::string log_file = join_paths({dir_, name + ".log"});
    std::shared_ptr<Sink> const log_sink = create_sink<BasicFileSink>(log_file);
    if (consumer_cnt > 0) {
        task_pool_ = create_task_pool(1024, consumer_cnt);
        logger_ = std::make_shared<AsyncLogger>(
            name, std::vector<std::shared_ptr<Sink>>{sink_, log_sink}, task_pool_);

    } else {
        logger_ =
            std::make_shared<SyncLogger>(name, std::vector<std::shared_ptr<Sink>>{sink_, log_sink});
    }
    logger_->set_level(LogLevel::Trace);
}

TEST_F(LoggingMPMCTest, SyncSpsc)
{
    constexpr uint32_t kLogCnt = 2048;
    constexpr uint32_t kProducerCnt = 1;
    constexpr uint32_t kConsumerCnt = 0;
    init_logger(test_info_, kConsumerCnt);
    run_test(kProducerCnt, kLogCnt);
}

TEST_F(LoggingMPMCTest, AsyncSpsc)
{
    constexpr uint32_t kLogCnt = 2048;
    constexpr uint32_t kProducerCnt = 1;
    constexpr uint32_t kConsumerCnt = 1;
    init_logger(test_info_, kConsumerCnt);
    run_test(kProducerCnt, kLogCnt);
}

TEST_F(LoggingMPMCTest, SyncMpsc)
{
    constexpr uint32_t kLogCnt = 2048;
    constexpr uint32_t kProducerCnt = 5;
    constexpr uint32_t kConsumerCnt = 0;
    init_logger(test_info_, kConsumerCnt);
    run_test(kProducerCnt, kLogCnt);
}

TEST_F(LoggingMPMCTest, AsyncMpsc)
{
    constexpr uint32_t kLogCnt = 2048;
    constexpr uint32_t kProducerCnt = 5;
    constexpr uint32_t kConsumerCnt = 1;
    init_logger(test_info_, kConsumerCnt);
    run_test(kProducerCnt, kLogCnt);
}

TEST_F(LoggingMPMCTest, AsyncSpmc)
{
    constexpr uint32_t kLogCnt = 2048;
    constexpr uint32_t kProducerCnt = 1;
    constexpr uint32_t kConsumerCnt = 5;
    init_logger(test_info_, kConsumerCnt);
    run_test(kProducerCnt, kLogCnt);
}

TEST_F(LoggingMPMCTest, AsyncMpmc)
{
    constexpr uint32_t kLogCnt = 2048;
    constexpr uint32_t kProducerCnt = 5;
    constexpr uint32_t kConsumerCnt = 5;
    init_logger(test_info_, kConsumerCnt);
    run_test(kProducerCnt, kLogCnt);
}

}  // namespace logging_test
