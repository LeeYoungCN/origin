/**
 * @file test_sink_st_api.cpp
 * @brief test_sink_st_api 测试。
 */
#include "gtest/gtest.h"

#include <memory>
#include <string>

#include "origin/common/common_error_code.h"

#include "origin/filesystem/filesystem.h"

#include "origin/logging/c/logging_c.h"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/sinks/sink.hpp"

#include "detail/common.hpp"

using namespace origin::logging;
using namespace origin::filesystem;

namespace logging_test {
class TestSinkStApi : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;
    void init_sink(const testing::TestInfo* test_info_);

    std::string dir_ = get_log_dir();
    SinkSt* null_sink_ = create_mock_sink_st(nullptr);
    LoggerSt* logger_{nullptr};
    SinkSt* sink_{nullptr};
    std::string name_;
    std::string file_;
    const char* pattern_ = "[%s:%!][%g:%#][%n][%L][Tid: %t][%l]Pid: %P]: %v";
};

void TestSinkStApi::init_sink(const testing::TestInfo* test_info_)
{
    name_ = get_logger_name(test_info_);
    file_ = join_paths({dir_, name_ + ".log"});
    sink_ = origin_create_basic_file_sink(file_.c_str(), true);
    logger_ = origin_create_sync_logger(name_.c_str(), &sink_, 1);
    origin_logger_set_level(logger_, LOG_LEVEL_C_TRACE);
    origin_sink_set_level(sink_, LOG_LEVEL_C_TRACE);
    EXPECT_TRUE(is_file(file_));
}

void TestSinkStApi::SetUp()
{
    EXPECT_EQ(delete_directory(dir_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir_));
}

void TestSinkStApi::TearDown()
{
    origin_destroy_logger(logger_);
    origin_destroy_sink(sink_);
    destroy_mock_sink_st(null_sink_);
    EXPECT_EQ(delete_directory(dir_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir_));
}

TEST_F(TestSinkStApi, set_pattern)
{
    init_sink(test_info_);

    origin_sink_set_pattern(sink_, pattern_);
    LogMsg const log_msg = create_log_msg(LOG_SRC_LOCAL, name_, LogLevel::Info, "Test message.");
    origin_logger_log(logger_,
                      log_msg.source.file.c_str(),
                      log_msg.source.line,
                      log_msg.source.func.c_str(),
                      LOG_LEVEL_C_INFO,
                      "%s",
                      log_msg.data.c_str());
    origin_logger_flush(logger_);

    std::string expected;
    auto formatter = std::make_unique<PatternFormatter>(pattern_);
    formatter->format(log_msg, expected);
    EXPECT_EQ(read_text_file(file_), expected + '\n');
}

TEST_F(TestSinkStApi, set_pattern_failed_when_pattern_empty)
{
    init_sink(test_info_);
    origin_sink_set_pattern(sink_, "");
}

TEST_F(TestSinkStApi, set_pattern_failed_when_pattern_nullptr)
{
    init_sink(test_info_);
    origin_sink_set_pattern(sink_, nullptr);
}

TEST_F(TestSinkStApi, set_pattern_failed_when_sink_nullptr)
{
    origin_sink_set_pattern(nullptr, pattern_);
    origin_sink_set_pattern(null_sink_, pattern_);
}

TEST_F(TestSinkStApi, set_formatter)
{
    init_sink(test_info_);

    auto formatter_st = origin_create_pattern_formatter(pattern_);
    origin_sink_set_formatter(sink_, formatter_st);
    origin_destroy_formatter(formatter_st);

    LogMsg const log_msg = create_log_msg(LOG_SRC_LOCAL, name_, LogLevel::Info, "Test message.");
    origin_logger_log(logger_,
                      log_msg.source.file.c_str(),
                      log_msg.source.line,
                      log_msg.source.func.c_str(),
                      LOG_LEVEL_C_INFO,
                      "%s",
                      log_msg.data.c_str());
    origin_logger_flush(logger_);

    std::string expected;
    auto formatter = std::make_unique<PatternFormatter>(pattern_);
    formatter->format(log_msg, expected);
    EXPECT_EQ(read_text_file(file_), expected + '\n');
}

TEST_F(TestSinkStApi, set_formatter_failed_when_sink_nullptr)
{
    init_sink(test_info_);
    auto formatter_st = origin_create_pattern_formatter(pattern_);
    origin_sink_set_formatter(nullptr, formatter_st);
    origin_sink_set_formatter(null_sink_, formatter_st);
    origin_destroy_formatter(formatter_st);
}

TEST_F(TestSinkStApi, set_formatter_failed_when_formatter_nullptr)
{
    init_sink(test_info_);
    origin_sink_set_formatter(sink_, nullptr);
    auto null_formatter = origin_create_pattern_formatter(nullptr);
    origin_sink_set_formatter(sink_, null_formatter);
    origin_destroy_formatter(null_formatter);
}

TEST_F(TestSinkStApi, log_level_filter)
{
    init_sink(test_info_);

    for (const LogLevelC filter_level : c_log_levels) {
        origin_sink_set_level(sink_, filter_level);
        EXPECT_EQ(origin_sink_level(sink_), filter_level);
        for (const LogLevelC level : c_log_levels) {
            if (level == LOG_LEVEL_C_OFF) {
                EXPECT_FALSE(origin_sink_should_log(sink_, level));
            } else if (level >= origin_sink_level(sink_)) {
                EXPECT_TRUE(origin_sink_should_log(sink_, level));
            } else {
                EXPECT_FALSE(origin_sink_should_log(sink_, level));
            }
        }
    }
}

TEST_F(TestSinkStApi, set_level_failed_when_sink_nullptr)
{
    init_sink(test_info_);
    origin_sink_set_level(nullptr, LOG_LEVEL_C_INFO);
    origin_sink_set_level(null_sink_, LOG_LEVEL_C_INFO);
}

TEST_F(TestSinkStApi, set_level_failed_when_level_invalid)
{
    init_sink(test_info_);
    origin_sink_set_level(sink_, kInvalidLevelC);
}

TEST_F(TestSinkStApi, should_log_failed_when_sink_nullptr)
{
    init_sink(test_info_);
    EXPECT_FALSE(origin_sink_should_log(nullptr, LOG_LEVEL_C_INFO));
    EXPECT_FALSE(origin_sink_should_log(null_sink_, LOG_LEVEL_C_INFO));
}

TEST_F(TestSinkStApi, level_failed_when_sink_nullptr)
{
    init_sink(test_info_);
    EXPECT_EQ(origin_sink_level(nullptr), LOG_LEVEL_C_OFF);
    EXPECT_EQ(origin_sink_level(null_sink_), LOG_LEVEL_C_OFF);
}

}  // namespace logging_test
