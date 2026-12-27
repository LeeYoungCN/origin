/**
 * @file sink_api_test.cpp
 * @brief sink_api_test 测试。
 */
#include "gtest/gtest.h"

#include <memory>
#include <stdexcept>
#include <string>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"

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

// 用例临时重定向调试日志并抬高级别，结束时恢复，避免影响同进程其他测试。
class DebugOutputGuard {
public:
    DebugOutputGuard() : level_(ORIGIN_DEBUG_LOGGER().get_level()) {}
    ~DebugOutputGuard()
    {
        (void)ORIGIN_DEBUG_LOGGER().set_output(origin::debug::Output::Stdout);
        ORIGIN_DEBUG_LOGGER().set_level(level_);
    }
    DebugOutputGuard(const DebugOutputGuard&) = delete;
    DebugOutputGuard& operator=(const DebugOutputGuard&) = delete;

private:
    origin::debug::Level level_;
};
}  // namespace

class SinkApiTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;
    void init_sink(const testing::TestInfo* test_info);

    std::string dir_ = get_log_dir();
    std::shared_ptr<BasicFileSink> sink_;
    std::string name_;
    std::string file_;
    origin::debug::Level level_ = ORIGIN_DEBUG_LOGGER().get_level();
};

void SinkApiTest::init_sink(const testing::TestInfo* test_info)
{
    name_ = get_logger_name(test_info);
    file_ = join_paths({dir_, name_ + ".log"});
    sink_ = std::make_shared<BasicFileSink>(file_, true);
    sink_->set_level(LogLevel::Trace);
    EXPECT_TRUE(is_file(file_));
}

void SinkApiTest::SetUp()
{
    EXPECT_EQ(delete_directory(dir_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir_));
}

void SinkApiTest::TearDown()
{
    // 用例只临时调整级别，结束时恢复到进入测试前的值。
    ORIGIN_DEBUG_LOGGER().set_level(level_);
    sink_.reset();
    EXPECT_EQ(delete_directory(dir_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir_));
}

TEST_F(SinkApiTest, ParamString)
{
    init_sink(test_info_);
    EXPECT_FALSE(sink_->param_string().empty());
}

TEST_F(SinkApiTest, SetPattern)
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

TEST_F(SinkApiTest, SetPatternFailedWhenPatternEmpty)
{
    init_sink(test_info_);
    EXPECT_THROW(sink_->set_pattern(""), std::invalid_argument);
}

TEST_F(SinkApiTest, SetFormatter)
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

TEST_F(SinkApiTest, LogFailureIsReported)
{
    DebugOutputGuard debug_guard;
    init_sink(test_info_);
    sink_->set_formatter(std::make_unique<ThrowingFormatter>());

    // sink 故障经 ORIGIN_DEBUG_ERROR 上报，重定向到文件捕获；需要运行时级别允许 ERR。
    const std::string debug_file = join_paths({dir_, name_ + ".debug.log"});
    ASSERT_TRUE(
        ORIGIN_DEBUG_LOGGER().set_output(origin::debug::Output::File, debug_file, true));
    ORIGIN_DEBUG_LOGGER().set_level(origin::debug::Level::Error);

    EXPECT_NO_THROW(sink_->log(create_log_msg(LOG_SRC_LOCAL, name_, LogLevel::Info, "Test.")));

    EXPECT_NE(read_text_file(debug_file).find("Sink log failed"), std::string::npos);
}

TEST_F(SinkApiTest, NonStdExceptionIsReported)
{
    DebugOutputGuard debug_guard;
    init_sink(test_info_);
    sink_->set_formatter(std::make_unique<ThrowingNonStdFormatter>());

    // sink 故障经 ORIGIN_DEBUG_ERROR 上报，重定向到文件捕获；需要运行时级别允许 ERR。
    const std::string debug_file = join_paths({dir_, name_ + ".debug.log"});
    ASSERT_TRUE(
        ORIGIN_DEBUG_LOGGER().set_output(origin::debug::Output::File, debug_file, true));
    ORIGIN_DEBUG_LOGGER().set_level(origin::debug::Level::Error);

    EXPECT_NO_THROW(sink_->log(create_log_msg(LOG_SRC_LOCAL, name_, LogLevel::Info, "Test.")));

    EXPECT_NE(read_text_file(debug_file).find("unknown exception"), std::string::npos);
}

TEST_F(SinkApiTest, LogLevelFilter)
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
