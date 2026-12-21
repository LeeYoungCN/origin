/**
 * @file registry_c_test.cpp
 * @brief registry_c_test 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <string>

#include "origin/logging/c/logging_c.h"

#include "detail/common.hpp"

namespace logging_test {
using namespace origin::logging;

class RegistryCTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override;

    SinkSt* sink_ = origin_create_stdout_sink();
};

void RegistryCTest::TearDown()
{
    origin_destroy_sink(sink_);
    origin_logging_shutdown();
}

TEST_F(RegistryCTest, RegisterLogger)
{
    const std::string name = get_logger_name(test_info_);

    auto logger = origin_create_sync_logger(name.c_str(), &sink_, 1);
    EXPECT_TRUE(origin_logging_register_logger(logger));
    EXPECT_TRUE(origin_logging_is_logger_exists(name.c_str()));
    origin_destroy_logger(logger);
}

TEST_F(RegistryCTest, RegisterLoggerFailedWhenLoggerIsNullptr)
{
    EXPECT_FALSE(origin_logging_register_logger(nullptr));

    auto logger = create_mock_logger_st(nullptr);
    EXPECT_FALSE(origin_logging_register_logger(logger));
    destroy_mock_logger_st(logger);
}

TEST_F(RegistryCTest, RegisterLoggerFailedWhenLoggerAlreadyExists)
{
    const std::string name = get_logger_name(test_info_);

    auto logger = origin_create_sync_logger(name.c_str(), &sink_, 1);
    EXPECT_TRUE(origin_logging_register_logger(logger));
    EXPECT_TRUE(origin_logging_is_logger_exists(name.c_str()));

    auto logger1 = origin_create_sync_logger(name.c_str(), &sink_, 1);
    EXPECT_FALSE(origin_logging_register_logger(logger1));

    origin_destroy_logger(logger);
    origin_destroy_logger(logger1);
}

TEST_F(RegistryCTest, GetLogger)
{
    const std::string name = get_logger_name(test_info_);

    auto logger = origin_create_sync_logger(name.c_str(), &sink_, 1);
    EXPECT_TRUE(origin_logging_register_logger(logger));

    auto logger1 = origin_logging_get_logger(name.c_str());
    EXPECT_NE(logger1, nullptr);
    EXPECT_EQ(((MockLoggerSt*)logger)->ptr, ((MockLoggerSt*)logger1)->ptr);

    origin_destroy_logger(logger);
    origin_destroy_logger(logger1);
}

TEST_F(RegistryCTest, GetLoggerWhenLoggerNotExist)
{
    const std::string name = get_logger_name(test_info_);

    EXPECT_EQ(nullptr, origin_logging_get_logger(name.c_str()));
}

TEST_F(RegistryCTest, RemoveLoggerWhenLoggerExist)
{
    const std::string name = get_logger_name(test_info_);

    auto logger = origin_create_sync_logger(name.c_str(), &sink_, 1);
    EXPECT_TRUE(origin_logging_register_logger(logger));

    auto logger1 = origin_logging_get_logger(name.c_str());
    EXPECT_EQ(((MockLoggerSt*)logger)->ptr, ((MockLoggerSt*)logger1)->ptr);

    origin_logging_remove_logger(name.c_str());

    EXPECT_EQ(nullptr, origin_logging_get_logger(name.c_str()));
    EXPECT_FALSE(origin_logging_is_logger_exists(name.c_str()));

    origin_destroy_logger(logger);
    origin_destroy_logger(logger1);
}

TEST_F(RegistryCTest, RemoveLoggerWhenLoggerIsRootLogger)
{
    const std::string name = get_logger_name(test_info_);

    auto logger = origin_create_sync_logger(name.c_str(), &sink_, 1);
    EXPECT_TRUE(origin_logging_register_logger(logger));
    origin_logging_set_root_logger(logger);

    auto logger1 = origin_logging_get_logger(name.c_str());
    EXPECT_EQ(((MockLoggerSt*)logger)->ptr, ((MockLoggerSt*)logger1)->ptr);

    origin_logging_remove_logger(name.c_str());
    EXPECT_EQ(nullptr, origin_logging_get_logger(name.c_str()));
    EXPECT_EQ(nullptr, origin_logging_root_logger());
    EXPECT_FALSE(origin_logging_is_logger_exists(name.c_str()));

    origin_destroy_logger(logger);
    origin_destroy_logger(logger1);
}

TEST_F(RegistryCTest, RemoveLoggerWhenLoggerNotExist)
{
    const std::string name = get_logger_name(test_info_);

    EXPECT_FALSE(origin_logging_is_logger_exists(name.c_str()));
    origin_logging_remove_logger(name.c_str());
    EXPECT_EQ(nullptr, origin_logging_get_logger(name.c_str()));
    EXPECT_FALSE(origin_logging_is_logger_exists(name.c_str()));
}

TEST_F(RegistryCTest, IsLoggerExist)
{
    const std::string name = get_logger_name(test_info_);
    auto logger = origin_create_sync_logger(name.c_str(), &sink_, 1);
    EXPECT_TRUE(origin_logging_register_logger(logger));
    EXPECT_TRUE(origin_logging_is_logger_exists(name.c_str()));
    origin_destroy_logger(logger);
}

TEST_F(RegistryCTest, IsLoggerExistWhenLoggerNotExist)
{
    const std::string name = get_logger_name(test_info_);
    EXPECT_FALSE(origin_logging_is_logger_exists(name.c_str()));
}

TEST_F(RegistryCTest, RegisterOrReplaceLogger)
{
    const std::string name = get_logger_name(test_info_);

    auto logger = origin_create_sync_logger(name.c_str(), &sink_, 1);
    origin_logging_register_or_replace_logger(logger);

    auto logger1 = origin_create_sync_logger(name.c_str(), &sink_, 1);
    origin_logging_register_or_replace_logger(logger1);

    auto logger2 = origin_logging_get_logger(name.c_str());
    EXPECT_EQ(((MockLoggerSt*)logger1)->ptr, ((MockLoggerSt*)logger2)->ptr);
    origin_destroy_logger(logger);
    origin_destroy_logger(logger1);
    origin_destroy_logger(logger2);
}

TEST_F(RegistryCTest, RemoveAllLoggers)
{
    const std::string name = get_logger_name(test_info_);

    auto logger1 = origin_create_sync_logger(name.c_str(), &sink_, 1);
    EXPECT_TRUE(origin_logging_register_logger(logger1));

    const std::string name2 = name + "_2";
    auto logger2 = origin_create_sync_logger(name2.c_str(), &sink_, 1);
    EXPECT_TRUE(origin_logging_register_logger(logger2));

    EXPECT_TRUE(origin_logging_is_logger_exists(name.c_str()));
    EXPECT_TRUE(origin_logging_is_logger_exists(name2.c_str()));

    origin_logging_remove_all();

    EXPECT_FALSE(origin_logging_is_logger_exists(name.c_str()));
    EXPECT_FALSE(origin_logging_is_logger_exists(name2.c_str()));

    origin_destroy_logger(logger1);
    origin_destroy_logger(logger2);
}

TEST_F(RegistryCTest, SetRootTaskPool)
{
    constexpr uint32_t kCapacity = 10;
    constexpr uint32_t kThreadCnt = 1;
    auto task_pool = origin_create_task_pool(kCapacity, kThreadCnt);
    EXPECT_TRUE(origin_logging_set_root_task_pool(task_pool));
    auto task_pool1 = origin_logging_root_task_pool();
    EXPECT_EQ(((MockTaskPoolSt*)task_pool)->ptr, ((MockTaskPoolSt*)task_pool1)->ptr);

    origin_destroy_task_pool(task_pool);
    origin_destroy_task_pool(task_pool1);
}

TEST_F(RegistryCTest, SetRootTaskPoolFailedWhenTaskPoolIsNullptr)
{
    EXPECT_FALSE(origin_logging_set_root_task_pool(nullptr));
    EXPECT_EQ(nullptr, origin_logging_root_task_pool());

    auto mock_task_pool = create_mock_task_pool_st(nullptr);
    EXPECT_FALSE(origin_logging_set_root_task_pool(mock_task_pool));
    EXPECT_EQ(nullptr, origin_logging_root_task_pool());
    destroy_mock_task_pool_st(mock_task_pool);
}

TEST_F(RegistryCTest, SetRootTaskPoolFailedWhenTaskPoolAlreadyExists)
{
    constexpr uint32_t kCapacity = 10;
    constexpr uint32_t kThreadCnt = 1;
    auto task_pool = origin_create_task_pool(kCapacity, kThreadCnt);
    EXPECT_TRUE(origin_logging_set_root_task_pool(task_pool));

    auto task_pool1 = origin_create_task_pool(kCapacity, kThreadCnt);
    EXPECT_FALSE(origin_logging_set_root_task_pool(task_pool1));

    auto task_pool2 = origin_logging_root_task_pool();
    EXPECT_EQ(((MockTaskPoolSt*)task_pool2)->ptr, ((MockTaskPoolSt*)task_pool)->ptr);
    origin_destroy_task_pool(task_pool);
    origin_destroy_task_pool(task_pool1);
    origin_destroy_task_pool(task_pool2);
}

TEST_F(RegistryCTest, GetRootTaskPoolFailedWhenNotSet)
{
    EXPECT_EQ(nullptr, origin_logging_root_task_pool());
}

TEST_F(RegistryCTest, CreateTaskPoolWithDefaults)
{
    auto task_pool = origin_create_task_pool_default();
    ASSERT_NE(nullptr, task_pool);
    origin_destroy_task_pool(task_pool);
}

}  // namespace logging_test
