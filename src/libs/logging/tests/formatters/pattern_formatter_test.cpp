/**
 * @file pattern_formatter_test.cpp
 * @brief pattern_formatter_test 测试。
 */
#include "origin/logging/formatters/pattern_formatter.hpp"

#include "gtest/gtest.h"

#include <format>
#include <stdexcept>
#include <string>
#include <string_view>

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"
#include "origin/process/process.h"
#include "origin/thread/thread.h"

#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/log_source.hpp"

#include "detail/common.hpp"

namespace logging_test {

using namespace origin::logging;
using namespace origin::thread;
using namespace origin::date_time;
using namespace origin::process;
using namespace origin::filesystem;

class PatternFormatterTest : public ::testing::Test {
protected:
    static constexpr std::string_view kFormatterDefaultTimePattern = "%Y-%m-%d %H:%M:%S.%3f";
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};
};

/**
 * d: Date time;
 * n: Logger name;
 * l: Log level short name;
 * L: Log level full name;
 * s: File name;
 * g: File path;
 * #: Line number;
 * !: Function name;
 * t: Thread ID;
 * P: Process ID;
 * v: Log message;
 */

TEST_F(PatternFormatterTest, CreateFailedWhenPatternEmpty)
{
    EXPECT_THROW(PatternFormatter(""), std::invalid_argument);
}

TEST_F(PatternFormatterTest, DateTime)
{
    PatternFormatter formatter("%d");
    LogMsg msg;
    msg.timestamp = get_now_timestamp_ms();
    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, format_time_string(msg.timestamp, kFormatterDefaultTimePattern));
}

TEST_F(PatternFormatterTest, LoggerName)
{
    PatternFormatter formatter("%n");
    LogMsg msg;
    msg.logger_name = test_info_->name();
    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, test_info_->name());
}

TEST_F(PatternFormatterTest, AbbrLogLevel)
{
    PatternFormatter formatter("%l");
    LogMsg msg;
    for (const LogLevel level : log_levels) {
        msg.level = level;
        std::string content;
        formatter.format(msg, content);
        EXPECT_EQ(content, log_level_abbr_name(level));
    }
}

TEST_F(PatternFormatterTest, FullLogLevel)
{
    PatternFormatter formatter("%L");
    LogMsg msg;
    for (const LogLevel level : log_levels) {
        msg.level = level;
        std::string content;
        formatter.format(msg, content);
        EXPECT_EQ(content, log_level_full_name(level));
    }
}

TEST_F(PatternFormatterTest, FileName)
{
    PatternFormatter formatter("%s");
    LogMsg msg;
    msg.source.file = __FILE__;
    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, get_filename(__FILE__));
}

TEST_F(PatternFormatterTest, FilePath)
{
    PatternFormatter formatter("%g");
    LogMsg msg;
    msg.source.file = __FILE__;
    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, __FILE__);
}

TEST_F(PatternFormatterTest, LineNumber)
{
    PatternFormatter formatter("%#");
    LogMsg msg;
    for (int i = 0; i < 100; i++) {
        msg.source.line = i;
        std::string content;
        formatter.format(msg, content);
        EXPECT_EQ(content, std::to_string(i));
    }
}

TEST_F(PatternFormatterTest, FunctionName)
{
    PatternFormatter formatter("%!");
    LogMsg msg;
    msg.source.func = __func__;
    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, __func__);
}

TEST_F(PatternFormatterTest, ThreadId)
{
    PatternFormatter formatter("%t");
    LogMsg msg;
    msg.thread_id = get_curr_thread_id();
    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, std::to_string(get_curr_thread_id()));
}

TEST_F(PatternFormatterTest, ProcessId)
{
    PatternFormatter formatter("%P");
    LogMsg msg;
    msg.proc_id = get_curr_proc_id();
    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, std::to_string(get_curr_proc_id()));
}

TEST_F(PatternFormatterTest, LogMessage)
{
    PatternFormatter formatter("%v");
    LogMsg msg;

    msg.data = test_info_->name();
    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, msg.data);
}

TEST_F(PatternFormatterTest, Percent)
{
    PatternFormatter formatter("%%");
    const LogMsg msg;

    std::string content;
    formatter.format(msg, content);
    EXPECT_EQ(content, "%");
}

TEST_F(PatternFormatterTest, DefaultPattern)
{
    PatternFormatter formatter;
    LogMsg msg = create_log_msg(LOG_SRC_LOCAL, test_info_->name(), LogLevel::Error, "test message");
    std::string content;
    formatter.format(msg, content);
    // "[%d][%L][%s:%#]: %v"
    const std::string expect =
        std::format("[{}][{}][{}:{}]: {}",
                    format_time_string(msg.timestamp, kFormatterDefaultTimePattern),
                    log_level_abbr_name(msg.level),
                    get_filename(msg.source.file),
                    msg.source.line,
                    msg.data);

    EXPECT_EQ(content, expect);
}

}  // namespace logging_test
