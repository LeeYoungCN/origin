/**
 * @file test_logging_api.cpp
 * @brief test_logging_api 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

#include "origin/logging/detail/constants.h"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/sync_logger.hpp"
#include "origin/logging/logging.hpp"
#include "origin/logging/sinks/stdout_sink.hpp"

#include "detail/common.hpp"
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

namespace logging_test {
using namespace origin::logging;

class TestLoggingApi : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override;
};

void TestLoggingApi::TearDown()
{
    shutdown();
}

TEST_F(TestLoggingApi, register_logger)
{
    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger, StdoutSink>(name);
    EXPECT_TRUE(register_logger(logger));
    EXPECT_TRUE(is_logger_exists(name));
}

TEST_F(TestLoggingApi, register_logger_failed_when_logger_is_nullptr)
{
    EXPECT_FALSE(register_logger(nullptr));
}

TEST_F(TestLoggingApi, register_logger_failed_when_logger_already_exists)
{
    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger, StdoutSink>(name);
    EXPECT_TRUE(register_logger(logger));
    auto logger2 = create_logger<SyncLogger, StdoutSink>(name);
    EXPECT_FALSE(register_logger(logger2));
}

TEST_F(TestLoggingApi, get_logger)
{
    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger, StdoutSink>(name);
    EXPECT_TRUE(register_logger(logger));
    auto logger2 = get_logger(name);
    EXPECT_EQ(logger, logger2);
}

TEST_F(TestLoggingApi, get_logger_when_logger_not_exist)
{
    const std::string name = get_logger_name(test_info_);
    auto logger = get_logger(name);
    EXPECT_EQ(nullptr, logger);
}

TEST_F(TestLoggingApi, remove_logger_when_logger_exist)
{
    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger, StdoutSink>(name);
    EXPECT_TRUE(register_logger(logger));

    auto logger2 = get_logger(name);
    EXPECT_EQ(logger, logger2);

    remove_logger(name);
    auto logger3 = get_logger(name);
    EXPECT_EQ(nullptr, logger3);
    EXPECT_FALSE(is_logger_exists(name));
}

TEST_F(TestLoggingApi, remove_logger_when_logger_is_root_logger)
{
    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger, StdoutSink>(name);
    set_root_logger(logger);

    auto logger2 = get_logger(name);
    EXPECT_EQ(logger, logger2);

    remove_logger(name);
    EXPECT_EQ(nullptr, get_logger(name));
    EXPECT_EQ(nullptr, root_logger());
    EXPECT_FALSE(is_logger_exists(name));
}

TEST_F(TestLoggingApi, remove_logger_when_logger_not_exist)
{
    const std::string name = get_logger_name(test_info_);
    EXPECT_FALSE(is_logger_exists(name));
    remove_logger(name);
    auto logger = get_logger(name);
    EXPECT_EQ(nullptr, logger);
    EXPECT_FALSE(is_logger_exists(name));
}

TEST_F(TestLoggingApi, is_logger_exist)
{
    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger, StdoutSink>(name);
    EXPECT_FALSE(is_logger_exists(name));
    EXPECT_TRUE(register_logger(logger));
    EXPECT_TRUE(is_logger_exists(name));
}

TEST_F(TestLoggingApi, is_logger_exist_when_logger_not_exist)
{
    const std::string name = get_logger_name(test_info_);
    EXPECT_FALSE(is_logger_exists(name));
}

TEST_F(TestLoggingApi, register_or_replace_logger)
{
    const std::string name = get_logger_name(test_info_);

    auto logger = create_logger<SyncLogger, StdoutSink>(name);
    register_or_replace_logger(logger);

    auto logger2 = create_logger<SyncLogger, StdoutSink>(name);
    register_or_replace_logger(logger2);

    auto logger3 = get_logger(name);
    EXPECT_EQ(logger2, logger3);
}

TEST_F(TestLoggingApi, remove_all_loggers)
{
    const std::string name1 = get_logger_name(test_info_);
    auto logger1 = create_logger<SyncLogger, StdoutSink>(name1);
    EXPECT_TRUE(register_logger(logger1));

    const std::string name2 = name1 + "_2";
    auto logger2 = create_logger<SyncLogger, StdoutSink>(name2);
    EXPECT_TRUE(register_logger(logger2));

    EXPECT_TRUE(is_logger_exists(name1));
    EXPECT_TRUE(is_logger_exists(name2));

    remove_all();

    EXPECT_FALSE(is_logger_exists(name1));
    EXPECT_FALSE(is_logger_exists(name2));
}

TEST_F(TestLoggingApi, set_root_task_pool)
{
    constexpr uint32_t kCapacity = 10;
    constexpr uint32_t kThreadCnt = 1;
    auto task_pool = create_task_pool(kCapacity, kThreadCnt);
    EXPECT_TRUE(set_root_task_pool(task_pool));
    auto task_pool1 = root_task_pool();
    EXPECT_EQ(task_pool, task_pool1);
}

TEST_F(TestLoggingApi, set_root_task_pool_failed_when_task_pool_is_nullptr)
{
    EXPECT_FALSE(set_root_task_pool(nullptr));
    auto task_pool1 = root_task_pool();
    EXPECT_EQ(nullptr, task_pool1);
}

TEST_F(TestLoggingApi, set_root_task_pool_failed_when_task_pool_already_exists)
{
    constexpr uint32_t kCapacity = 10;
    constexpr uint32_t kThreadCnt = 1;
    auto task_pool = create_task_pool(kCapacity, kThreadCnt);
    EXPECT_TRUE(set_root_task_pool(task_pool));

    auto task_pool1 = create_task_pool(kCapacity, kThreadCnt);
    EXPECT_FALSE(set_root_task_pool(task_pool1));

    auto task_pool2 = root_task_pool();
    EXPECT_EQ(task_pool2, task_pool);
}

TEST_F(TestLoggingApi, get_root_task_pool_failed_when_not_set)
{
    auto task_pool = root_task_pool();
    EXPECT_EQ(nullptr, task_pool);
}

TEST_F(TestLoggingApi, create_task_pool_with_defaults)
{
    auto task_pool = create_task_pool();
    ASSERT_NE(nullptr, task_pool);
}

TEST_F(TestLoggingApi, create_task_pool_rejects_invalid_args)
{
    EXPECT_THROW(static_cast<void>(create_task_pool(0, 1)), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(create_task_pool(1, 0)), std::invalid_argument);
}

TEST_F(TestLoggingApi, create_task_pool_rejects_out_of_range_args)
{
    EXPECT_THROW(static_cast<void>(create_task_pool(TASK_POOL_MAX_CAPACITY + 1u, 1)),
                 std::out_of_range);
    EXPECT_THROW(static_cast<void>(create_task_pool(1, TASK_POOL_MAX_THREAD_CNT + 1u)),
                 std::out_of_range);
}

TEST_F(TestLoggingApi, log_all_writes_to_every_registered_logger)
{
    remove_all();  // 去掉进程启动时默认创建的 root logger，保证计数确定
    const std::string name1 = get_logger_name(test_info_);
    const std::string name2 = name1 + "_2";

    auto sink1 = std::make_shared<LogContentBufferSink>();
    auto sink2 = std::make_shared<LogContentBufferSink>();
    sink1->set_level(LogLevel::Trace);
    sink2->set_level(LogLevel::Trace);
    sink1->set_pattern("%n=%v");
    sink2->set_pattern("%n=%v");

    auto logger1 = create_logger<SyncLogger>(name1, sink1);
    auto logger2 = create_logger<SyncLogger>(name2, sink2);
    logger1->set_level(LogLevel::Trace);
    logger2->set_level(LogLevel::Trace);
    ASSERT_TRUE(register_logger(logger1));
    ASSERT_TRUE(register_logger(logger2));

    const uint32_t count = log_all(LOG_SRC_LOCAL, LogLevel::Info, "hello {}", 1);

    EXPECT_EQ(count, 2u);
    ASSERT_EQ(sink1->buffer().size(), 1u);
    ASSERT_EQ(sink2->buffer().size(), 1u);
    EXPECT_EQ(sink1->buffer()[0], name1 + "=hello 1");
    EXPECT_EQ(sink2->buffer()[0], name2 + "=hello 1");
}

TEST_F(TestLoggingApi, log_all_skips_logger_below_level)
{
    remove_all();
    const std::string name1 = get_logger_name(test_info_);
    const std::string name2 = name1 + "_2";

    auto sink1 = std::make_shared<LogContentBufferSink>();
    auto sink2 = std::make_shared<LogContentBufferSink>();
    sink1->set_level(LogLevel::Trace);
    sink2->set_level(LogLevel::Trace);
    sink1->set_pattern("%v");
    sink2->set_pattern("%v");

    auto logger1 = create_logger<SyncLogger>(name1, sink1);
    auto logger2 = create_logger<SyncLogger>(name2, sink2);
    logger1->set_level(LogLevel::Trace);
    logger2->set_level(LogLevel::Error);
    ASSERT_TRUE(register_logger(logger1));
    ASSERT_TRUE(register_logger(logger2));

    const uint32_t count = log_all(LOG_SRC_LOCAL, LogLevel::Info, "filtered");

    EXPECT_EQ(count, 1u);
    EXPECT_EQ(sink1->buffer().size(), 1u);
    EXPECT_EQ(sink2->buffer().size(), 0u);
}

TEST_F(TestLoggingApi, log_all_returns_zero_when_registry_empty)
{
    remove_all();
    EXPECT_EQ(log_all(LOG_SRC_LOCAL, LogLevel::Info, "nobody"), 0u);
}

TEST_F(TestLoggingApi, log_all_accepts_plain_string_without_recursion)
{
    remove_all();
    auto sink = std::make_shared<LogContentBufferSink>();
    sink->set_level(LogLevel::Trace);
    sink->set_pattern("%v");

    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger>(name, sink);
    logger->set_level(LogLevel::Trace);
    ASSERT_TRUE(register_logger(logger));

    // 走 const T& 重载：内部必须先转成 string_view 再委托，否则会递归到栈溢出
    const std::string text = "plain string";
    EXPECT_EQ(log_all(LOG_SRC_LOCAL, LogLevel::Info, text), 1u);

    ASSERT_EQ(sink->buffer().size(), 1u);
    EXPECT_EQ(sink->buffer()[0], text);
}

TEST_F(TestLoggingApi, log_all_accepts_formatted_and_string_view_message)
{
    remove_all();
    auto sink = std::make_shared<LogContentBufferSink>();
    sink->set_level(LogLevel::Trace);
    sink->set_pattern("%v");

    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger>(name, sink);
    logger->set_level(LogLevel::Trace);
    ASSERT_TRUE(register_logger(logger));

    EXPECT_EQ(log_all(LOG_SRC_LOCAL, LogLevel::Info, "{}", 42), 1u);
    ASSERT_EQ(sink->buffer().size(), 1u);
    EXPECT_EQ(sink->buffer()[0], "42");

    sink->clear();
    const std::string_view text = "from string_view";
    EXPECT_EQ(log_all(LOG_SRC_LOCAL, LogLevel::Info, text), 1u);
    ASSERT_EQ(sink->buffer().size(), 1u);
    EXPECT_EQ(sink->buffer()[0], text);
}

TEST_F(TestLoggingApi, log_all_treats_bare_literal_as_message)
{
    remove_all();
    auto sink = std::make_shared<LogContentBufferSink>();
    sink->set_level(LogLevel::Trace);
    sink->set_pattern("%v");

    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger>(name, sink);
    logger->set_level(LogLevel::Trace);
    ASSERT_TRUE(register_logger(logger));

    // 不带参数的字面量走 string_view 重载，不会被当成格式串解析
    EXPECT_EQ(log_all(LOG_SRC_LOCAL, LogLevel::Info, "{plain}"), 1u);
    ASSERT_EQ(sink->buffer().size(), 1u);
    EXPECT_EQ(sink->buffer()[0], "{plain}");
}

TEST_F(TestLoggingApi, set_level_all_applies_to_all_loggers)
{
    remove_all();
    const std::string name1 = get_logger_name(test_info_);
    const std::string name2 = name1 + "_2";
    auto logger1 = create_logger<SyncLogger, StdoutSink>(name1);
    auto logger2 = create_logger<SyncLogger, StdoutSink>(name2);
    ASSERT_TRUE(register_logger(logger1));
    ASSERT_TRUE(register_logger(logger2));

    set_level_all(LogLevel::Warn);

    EXPECT_EQ(logger1->level(), LogLevel::Warn);
    EXPECT_EQ(logger2->level(), LogLevel::Warn);

    // 之后经 initialize_logger 注册的 logger 继承全局级别
    auto logger3 = create_logger<SyncLogger, StdoutSink>(name1 + "_3");
    initialize_logger(logger3);
    EXPECT_EQ(logger3->level(), LogLevel::Warn);
}

TEST_F(TestLoggingApi, flush_on_all_applies_to_all_loggers)
{
    remove_all();
    const std::string name1 = get_logger_name(test_info_);
    const std::string name2 = name1 + "_2";
    auto logger1 = create_logger<SyncLogger, StdoutSink>(name1);
    auto logger2 = create_logger<SyncLogger, StdoutSink>(name2);
    ASSERT_TRUE(register_logger(logger1));
    ASSERT_TRUE(register_logger(logger2));

    flush_on_all(LogLevel::Error);

    EXPECT_EQ(logger1->flush_level(), LogLevel::Error);
    EXPECT_EQ(logger2->flush_level(), LogLevel::Error);
}

TEST_F(TestLoggingApi, flush_all_flushes_every_sink)
{
    remove_all();
    auto sink = std::make_shared<LogContentBufferSink>();
    sink->set_level(LogLevel::Trace);
    sink->set_pattern("%v");

    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger>(name, sink);
    logger->set_level(LogLevel::Trace);
    ASSERT_TRUE(register_logger(logger));

    logger->info("hello");
    ASSERT_EQ(sink->buffer().size(), 1u);
    EXPECT_EQ(sink->disk().size(), 0u);

    flush_all();

    EXPECT_EQ(sink->buffer().size(), 0u);
    EXPECT_EQ(sink->disk().size(), 1u);
}

TEST_F(TestLoggingApi, set_pattern_all_applies_to_all_loggers)
{
    remove_all();
    auto sink = std::make_shared<LogContentBufferSink>();
    sink->set_level(LogLevel::Trace);

    const std::string name = get_logger_name(test_info_);
    auto logger = create_logger<SyncLogger>(name, sink);
    logger->set_level(LogLevel::Trace);
    ASSERT_TRUE(register_logger(logger));

    set_pattern_all("%v");
    logger->info("hello");

    ASSERT_EQ(sink->buffer().size(), 1u);
    EXPECT_EQ(sink->buffer()[0], "hello");  // 没有前缀，说明 pattern 生效
}

}  // namespace logging_test
