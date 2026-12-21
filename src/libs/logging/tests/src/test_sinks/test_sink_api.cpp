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
    void init_sink(const testing::TestInfo* test_info_);

    std::string dir_ = get_log_dir();
    std::shared_ptr<BasicFileSink> sink_;
    std::string name_;
    std::string file_;
    OriginDbgLvl level_ = origin_get_debug_logger_level();
};

void TestSinkApi::init_sink(const testing::TestInfo* test_info_)
{
    name_ = get_logger_name(test_info_);
    file_ = join_paths({dir_, name_ + ".log"});
    sink_ = std::make_shared<BasicFileSink>(file_, true);
    sink_->set_level(LogLevel::Trace);
    EXPECT_TRUE(is_file(file_));
}

void TestSinkApi::SetUp()
{
    EXPECT_EQ(delete_directory(dir_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir_));
}

void TestSinkApi::TearDown()
{
    // 用例只临时调整级别，结束时恢复到进入测试前的值。
    origin_set_debug_logger_level(level_);
    sink_.reset();
    EXPECT_EQ(delete_directory(dir_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir_));
}

TEST_F(TestSinkApi, param_string)
{
    init_sink(test_info_);
    EXPECT_FALSE(sink_->param_string().empty());
}

TEST_F(TestSinkApi, set_pattern)
{
    init_sink(test_info_);

    const char* pattern = "[%d][%n][%L]: %v";
    sink_->set_pattern(pattern);

    LogMsg const log_msg = create_log_msg(LOG_SRC_LOCAL, name_, LogLevel::Info, "Test message.");
    sink_->log(log_msg);
    sink_->flush();

    std::string expected;
    auto formatter = std::make_unique<PatternFormatter>(pattern);
    formatter->format(log_msg, expected);
    EXPECT_EQ(read_text_file(file_), expected + '\n');
}

TEST_F(TestSinkApi, set_pattern_failed_when_pattern_empty)
{
    init_sink(test_info_);
    EXPECT_THROW(sink_->set_pattern(""), std::invalid_argument);
}

TEST_F(TestSinkApi, set_formatter)
{
    init_sink(test_info_);

    auto formatter = std::make_unique<PatternFormatter>("[%d][%g:%#][%n][%l]: %v");
    sink_->set_formatter(formatter->clone());

    LogMsg const log_msg = create_log_msg(LOG_SRC_LOCAL, name_, LogLevel::Info, "Test message.");
    sink_->log(log_msg);
    sink_->flush();

    std::string expected;
    formatter->format(log_msg, expected);
    EXPECT_EQ(read_text_file(file_), expected + '\n');
}

TEST_F(TestSinkApi, log_failure_is_reported)
{
    init_sink(test_info_);
    sink_->set_formatter(std::make_unique<ThrowingFormatter>());

    // 临时：sink 故障经 ORIGIN_DEBUG_ERR 上报，需要运行时级别允许 ERR。
    origin_set_debug_logger_level(ORG_DBG_LVL_ERR);

    std::ostringstream captured;
    auto* const old_buffer = std::cerr.rdbuf(captured.rdbuf());
    try {
        EXPECT_NO_THROW(sink_->log(create_log_msg(LOG_SRC_LOCAL, name_, LogLevel::Info, "Test.")));
    } catch (...) {
        std::cerr.rdbuf(old_buffer);
        throw;
    }
    std::cerr.rdbuf(old_buffer);

    EXPECT_NE(captured.str().find("Sink log failed"), std::string::npos);
}

TEST_F(TestSinkApi, non_std_exception_is_reported)
{
    init_sink(test_info_);
    sink_->set_formatter(std::make_unique<ThrowingNonStdFormatter>());

    // 临时：sink 故障经 ORIGIN_DEBUG_ERR 上报，需要运行时级别允许 ERR。
    origin_set_debug_logger_level(ORG_DBG_LVL_ERR);

    std::ostringstream captured;
    auto* const old_buffer = std::cerr.rdbuf(captured.rdbuf());
    try {
        EXPECT_NO_THROW(sink_->log(create_log_msg(LOG_SRC_LOCAL, name_, LogLevel::Info, "Test.")));
    } catch (...) {
        std::cerr.rdbuf(old_buffer);
        throw;
    }
    std::cerr.rdbuf(old_buffer);

    EXPECT_NE(captured.str().find("unknown exception"), std::string::npos);
}

TEST_F(TestSinkApi, log_level_filter)
{
    init_sink(test_info_);

    for (const LogLevel filter_level : log_levels) {
        sink_->set_level(filter_level);
        EXPECT_EQ(sink_->level(), filter_level);
        for (const LogLevel level : log_levels) {
            if (level == LogLevel::Off) {
                EXPECT_FALSE(sink_->should_log(level));
            } else if (level >= sink_->level()) {
                EXPECT_TRUE(sink_->should_log(level));
            } else {
                EXPECT_FALSE(sink_->should_log(level));
            }
        }
    }
}

}  // namespace logging_test
