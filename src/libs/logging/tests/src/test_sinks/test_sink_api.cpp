/**
 * @file test_sink_api.cpp
 * @brief test_sink_api 测试。
 */
#include "gtest/gtest.h"

#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include "origin/common/common_error_code.h"
#include "origin/common/debug/debug_logger.h"

#include "origin/filesystem/filesystem.h"

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/sinks/basic_file_sink.hpp"
#include "origin/logging/sinks/sink.hpp"

#include "detail/common.hpp"

using namespace origin::logging;
using namespace origin::filesystem;

namespace logging_test {
namespace {
class ThrowingFormatter : public Formatter {
public:
    void format(const LogMsg&, std::string&) override { throw std::runtime_error("format failed"); }

    [[nodiscard]] std::unique_ptr<Formatter> clone() const override
    {
        return std::make_unique<ThrowingFormatter>();
    }
};

class ThrowingNonStdFormatter : public Formatter {
public:
    // NOLINTNEXTLINE(hicpp-exception-baseclass): 故意抛出非 std::exception 异常
    void format(const LogMsg&, std::string&) override { throw 42; }

    [[nodiscard]] std::unique_ptr<Formatter> clone() const override
    {
        return std::make_unique<ThrowingNonStdFormatter>();
    }
};
}  // namespace

class TestSinkApi : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;
    void InitSink(const testing::TestInfo* test_info_);

    std::string _dir = get_log_dir();
    std::shared_ptr<BasicFileSink> _sink;
    std::string _name;
    std::string _file;
    OriginDbgLvl _level = origin_get_debug_logger_level();
};

void TestSinkApi::InitSink(const testing::TestInfo* test_info_)
{
    _name = get_logger_name(test_info_);
    _file = join_paths({_dir, _name + ".log"});
    _sink = std::make_shared<BasicFileSink>(_file, true);
    _sink->set_level(LogLevel::Trace);
    EXPECT_TRUE(is_file(_file));
}

void TestSinkApi::SetUp()
{
    EXPECT_EQ(delete_directory(_dir, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(_dir));
}

void TestSinkApi::TearDown()
{
    // 用例只临时调整级别，结束时恢复到进入测试前的值。
    origin_set_debug_logger_level(_level);
    _sink.reset();
    EXPECT_EQ(delete_directory(_dir, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(_dir));
}

TEST_F(TestSinkApi, param_string)
{
    InitSink(test_info_);
    EXPECT_FALSE(_sink->param_string().empty());
}

TEST_F(TestSinkApi, set_pattern)
{
    InitSink(test_info_);

    const char* pattern = "[%d][%n][%L]: %v";
    _sink->set_pattern(pattern);

    LogMsg const logMsg = create_log_msg(LOG_SRC_LOCAL, _name, LogLevel::Info, "Test message.");
    _sink->log(logMsg);
    _sink->flush();

    std::string expected;
    auto formatter = std::make_unique<PatternFormatter>(pattern);
    formatter->format(logMsg, expected);
    EXPECT_EQ(read_text_file(_file), expected + '\n');
}

TEST_F(TestSinkApi, set_pattern_failed_when_pattern_empty)
{
    InitSink(test_info_);
    EXPECT_THROW(_sink->set_pattern(""), std::invalid_argument);
}

TEST_F(TestSinkApi, set_formatter)
{
    InitSink(test_info_);

    auto formatter = std::make_unique<PatternFormatter>("[%d][%g:%#][%n][%l]: %v");
    _sink->set_formatter(formatter->clone());

    LogMsg const logMsg = create_log_msg(LOG_SRC_LOCAL, _name, LogLevel::Info, "Test message.");
    _sink->log(logMsg);
    _sink->flush();

    std::string expected;
    formatter->format(logMsg, expected);
    EXPECT_EQ(read_text_file(_file), expected + '\n');
}

TEST_F(TestSinkApi, log_failure_is_reported)
{
    InitSink(test_info_);
    _sink->set_formatter(std::make_unique<ThrowingFormatter>());

    // 临时：sink 故障经 ORIGIN_DEBUG_ERR 上报，需要运行时级别允许 ERR。
    origin_set_debug_logger_level(ORG_DBG_LVL_ERR);

    std::ostringstream captured;
    auto* const oldBuffer = std::cerr.rdbuf(captured.rdbuf());
    try {
        EXPECT_NO_THROW(_sink->log(create_log_msg(LOG_SRC_LOCAL, _name, LogLevel::Info, "Test.")));
    } catch (...) {
        std::cerr.rdbuf(oldBuffer);
        throw;
    }
    std::cerr.rdbuf(oldBuffer);

    EXPECT_NE(captured.str().find("Sink log failed"), std::string::npos);
}

TEST_F(TestSinkApi, non_std_exception_is_reported)
{
    InitSink(test_info_);
    _sink->set_formatter(std::make_unique<ThrowingNonStdFormatter>());

    // 临时：sink 故障经 ORIGIN_DEBUG_ERR 上报，需要运行时级别允许 ERR。
    origin_set_debug_logger_level(ORG_DBG_LVL_ERR);

    std::ostringstream captured;
    auto* const oldBuffer = std::cerr.rdbuf(captured.rdbuf());
    try {
        EXPECT_NO_THROW(_sink->log(create_log_msg(LOG_SRC_LOCAL, _name, LogLevel::Info, "Test.")));
    } catch (...) {
        std::cerr.rdbuf(oldBuffer);
        throw;
    }
    std::cerr.rdbuf(oldBuffer);

    EXPECT_NE(captured.str().find("unknown exception"), std::string::npos);
}

TEST_F(TestSinkApi, log_level_filter)
{
    InitSink(test_info_);

    for (const LogLevel filterLevel : LOG_LEVELS) {
        _sink->set_level(filterLevel);
        EXPECT_EQ(_sink->level(), filterLevel);
        for (const LogLevel level : LOG_LEVELS) {
            if (level == LogLevel::Off) {
                EXPECT_FALSE(_sink->should_log(level));
            } else if (level >= _sink->level()) {
                EXPECT_TRUE(_sink->should_log(level));
            } else {
                EXPECT_FALSE(_sink->should_log(level));
            }
        }
    }
}

}  // namespace logging_test
