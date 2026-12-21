/**
 * @file test_basic_file_sink.cpp
 * @brief test_basic_file_sink 测试。
 */
#include "gtest/gtest.h"

#include <stdexcept>
#include <string>
#include <string_view>

#include "origin/common/common_error_code.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/sinks/basic_file_sink.hpp"

#include "detail/common.hpp"

using namespace origin::logging;
using namespace origin::filesystem;

namespace logging_test {
class TestBasicFileSink : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;

protected:
    std::string dir_ = get_log_dir();
};

void TestBasicFileSink::SetUp()
{
    EXPECT_EQ(delete_directory(dir_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir_));
}

void TestBasicFileSink::TearDown()
{
    EXPECT_EQ(delete_directory(dir_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir_));
}

TEST_F(TestBasicFileSink, create_file_empty)
{
    EXPECT_THROW(const BasicFileSink sink(""), std::invalid_argument);
}

TEST_F(TestBasicFileSink, create_file_invalid_path)
{
    (void)create_directory(dir_);
    EXPECT_THROW(const BasicFileSink sink(dir_), std::runtime_error);
}

TEST_F(TestBasicFileSink, create_file_success)
{
    const std::string log_file = join_paths({dir_, get_logger_name(test_info_) + ".log"});
    const BasicFileSink sink(log_file);
    EXPECT_TRUE(is_file(log_file));
}

TEST_F(TestBasicFileSink, sink_log_level)
{
    const std::string log_file = join_paths({dir_, get_logger_name(test_info_) + ".log"});
    BasicFileSink sink(log_file);
    EXPECT_TRUE(is_file(log_file));

    for (const LogLevel level : log_levels) {
        sink.set_level(level);
        EXPECT_EQ(sink.level(), level);
        for (const LogLevel log_level : log_levels) {
            if (log_level == LogLevel::Off) {
                EXPECT_FALSE(sink.should_log(log_level));
            } else if (log_level >= sink.level()) {
                EXPECT_TRUE(sink.should_log(log_level));
            } else {
                EXPECT_FALSE(sink.should_log(log_level));
            }
        }
    }
}

TEST_F(TestBasicFileSink, sink_log_and_flush)
{
    const std::string log_file = join_paths({dir_, get_logger_name(test_info_) + ".log"});
    BasicFileSink sink(log_file);
    EXPECT_TRUE(is_file(log_file));
    auto file_size_before = get_file_size(log_file);

    sink.set_pattern("[%d][%l]: %v");

    constexpr std::string_view kMessage = "Test log message.";
    const std::string log_content = "[2024-01-01 12:00:00.000][E]: " + std::string(kMessage);

    const FileSize message_size = log_content.size() + 1;

    const LogMsg log_msg = create_log_msg(LOG_SRC_LOCAL, "logger", LogLevel::Info, kMessage);

    for (int i = 0; i < 100; ++i) {
        sink.log(log_msg);
        sink.flush();
        EXPECT_EQ(get_file_size(log_file), file_size_before + message_size);
        file_size_before += message_size;
    }
}

}  // namespace logging_test
