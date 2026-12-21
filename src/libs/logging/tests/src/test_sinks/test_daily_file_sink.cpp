/**
 * @file test_daily_file_sink.cpp
 * @brief test_daily_file_sink 测试。
 */

#include "gtest/gtest.h"

#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/constants/date_time_constants.h"
#include "origin/common/types/date_time_types.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"

#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/sinks/daily_file_sink.hpp"

#include "detail/common.hpp"

namespace logging_test {
using namespace origin::date_time;
using namespace origin::logging;
using namespace origin::filesystem;

class TestDailyFileSink : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;

protected:
    std::string calc_log_file(const std::string_view base_file, TimestampMs time);
    void test_rotate(const testing::TestInfo* test_info,
                     uint32_t hour,
                     uint32_t minute,
                     uint32_t rotation_days,
                     uint32_t day_interval = 1);
    void test_rotate_and_delete(const testing::TestInfo* test_info,
                                uint32_t max_files,
                                uint32_t exist_files,
                                uint32_t rotation_days);

protected:
    std::string dir_ = get_log_dir();
};

void TestDailyFileSink::SetUp()
{
    (void)delete_directory(dir_);
    EXPECT_FALSE(is_directory(dir_));
}

void TestDailyFileSink::TearDown()
{
    (void)delete_directory(dir_);
    EXPECT_FALSE(is_directory(dir_));
}

std::string TestDailyFileSink::calc_log_file(const std::string_view base_file, TimestampMs time)
{
    std::string filename_stem = get_stem(base_file);
    std::string extension = get_extension(base_file);
    std::string const filename =
        std::format("{}.{}{}", filename_stem, format_time_string(time, "%Y%m%d"), extension);
    return join_paths({dir_, filename});
}

void TestDailyFileSink::test_rotate(const testing::TestInfo* test_info,
                                    uint32_t hour,
                                    uint32_t minute,
                                    uint32_t rotation_days,
                                    uint32_t day_interval)
{
    TimestampMs const now = get_now_timestamp_ms();
    DateTimeSt const now_date_time = timestamp_to_date_time(now);
    DateTimeSt rotation_date_time = now_date_time;
    rotation_date_time.hour = hour;
    rotation_date_time.minute = minute;
    bool const is_after_now(diff_date_time(rotation_date_time, now_date_time) > 0);

    std::string const base_file = join_paths({dir_, get_logger_name(test_info) + ".log"});
    DailyFileSink sink(base_file, hour, minute);
    sink.set_pattern("[%d][%l][%n]: %v");
    sink.set_level(LogLevel::Trace);

    LogMsg log_msg = create_log_msg(LOG_SRC_LOCAL, test_info->name(), LogLevel::Error, "");
    std::vector<std::string> expect_files;

    for (uint32_t i = 0; i <= rotation_days; ++i) {
        log_msg.timestamp = now + i * day_interval * MILLIS_PER_DAY;
        log_msg.data = std::to_string(i);
        sink.log(log_msg);
        if (i != rotation_days) {
            expect_files.push_back(
                calc_log_file(base_file, log_msg.timestamp - (is_after_now ? MILLIS_PER_DAY : 0)));
        }
    }

    auto files = sink.get_file_list();
    EXPECT_EQ(files.size(), rotation_days);
    EXPECT_EQ(files.size(), expect_files.size());
    for (uint32_t i = 0; i < rotation_days; ++i) {
        EXPECT_EQ(files[i], expect_files[i]);
        EXPECT_TRUE(is_file(files[i]));
    }
}

void TestDailyFileSink::test_rotate_and_delete(const testing::TestInfo* test_info,
                                               uint32_t max_files,
                                               uint32_t exist_files,
                                               uint32_t rotation_days)
{
    TimestampMs const now = get_now_timestamp_ms();
    std::string const base_file = join_paths({dir_, get_logger_name(test_info) + ".log"});

    std::vector<std::string> all_files_list;
    for (uint32_t i = 0; i < exist_files; i++) {
        auto timestamp = now - (i + 1) * MILLIS_PER_DAY;
        std::string const file = calc_log_file(base_file, timestamp);
        (void)create_file(file);
        all_files_list.push_back(file);
        sleep_ms(10);
    }

    DailyFileSink sink(base_file, 0, 0, max_files);
    sink.set_pattern("[%d][%l][%n]: %v");
    sink.set_level(LogLevel::Trace);

    LogMsg log_msg = create_log_msg(LOG_SRC_LOCAL, test_info->name(), LogLevel::Error, "");

    for (uint32_t i = 0; i <= rotation_days; ++i) {
        log_msg.timestamp = now + i * MILLIS_PER_DAY;
        log_msg.data = std::to_string(i);
        sink.log(log_msg);
        if (i != rotation_days) {
            all_files_list.push_back(calc_log_file(base_file, log_msg.timestamp));
        }
    }

    auto curr_files = sink.get_file_list();
    EXPECT_LE(curr_files.size(), max_files);

    for (uint32_t i = 0, j = 0; i < all_files_list.size(); ++i) {
        const auto& file = all_files_list[i];
        if (i < all_files_list.size() - max_files) {
            EXPECT_FALSE(is_file(file));
        } else {
            EXPECT_EQ(curr_files[j++], file);
            EXPECT_TRUE(is_file(file));
        }
    }
}

TEST_F(TestDailyFileSink, create_normal)
{
    std::string const log_file = join_paths({dir_, get_logger_name(test_info_) + ".log"});
    DailyFileSink const sink(log_file);
    EXPECT_TRUE(is_file(sink.file()));
    EXPECT_EQ(sink.file(), log_file);
}

TEST_F(TestDailyFileSink, create_when_param_invalid)
{
    std::string const base_file = join_paths({dir_, get_logger_name(test_info_) + ".log"});
    EXPECT_THROW(DailyFileSink(""), std::invalid_argument);

    EXPECT_THROW(DailyFileSink(base_file, MAX_HOUR + 1, 0, DailyFileSink::kDefaultMaxFiles),
                 std::out_of_range);

    EXPECT_THROW(DailyFileSink(base_file, 0, MAX_MINUTE + 1, DailyFileSink::kDefaultMaxFiles),
                 std::out_of_range);
    EXPECT_THROW(DailyFileSink(base_file, 0, MAX_MINUTE + 1, DailyFileSink::kMaxFiles + 1),
                 std::out_of_range);
}

TEST_F(TestDailyFileSink, init_with_existing_files)
{
    (void)create_directory(dir_);
    EXPECT_TRUE(is_directory(dir_));

    const std::string filename_stem = get_logger_name(test_info_);
    const std::string base_file = join_paths({dir_, filename_stem + ".log"});
    const TimestampMs now = get_now_timestamp_ms();
    std::vector<std::string> valid_files;
    for (int32_t i = 10; i >= 0; --i) {
        const auto timestamp = now - i * MILLIS_PER_DAY;
        const std::string file = calc_log_file(base_file, timestamp);
        (void)create_file(file);
        valid_files.push_back(file);
        sleep_ms(10);
    }

    (void)create_file(base_file);
    (void)create_file(base_file + ".log");
    (void)create_file(join_paths({dir_, filename_stem + ".2026.log"}));
    (void)create_file(join_paths({dir_, filename_stem + ".202601.log"}));
    (void)create_file(join_paths({dir_, filename_stem + ".20260732.log"}));
    (void)create_file(join_paths({dir_, filename_stem + ".00000000.log"}));
    (void)create_file(join_paths({dir_, filename_stem + ".test.log"}));
    const DailyFileSink sink(base_file);
    const auto file_list = sink.get_file_list();
    ASSERT_EQ(file_list.size(), valid_files.size());
    for (uint32_t i = 0; i < valid_files.size(); ++i) {
        EXPECT_EQ(valid_files[i], file_list[i]);
    }
}

TEST_F(TestDailyFileSink, rotate_normal)
{
    constexpr uint32_t kRotationHour = 0;
    constexpr uint32_t kRotationMinute = 0;
    constexpr uint32_t kDays = 10;

    test_rotate(test_info_, kRotationHour, kRotationMinute, kDays);
}

TEST_F(TestDailyFileSink, rotate_day_interval)
{
    constexpr uint32_t kRotationHour = 0;
    constexpr uint32_t kRotationMinute = 0;
    constexpr uint32_t kDays = 10;
    constexpr uint32_t kInterval = 2;

    test_rotate(test_info_, kRotationHour, kRotationMinute, kDays, kInterval);
}

TEST_F(TestDailyFileSink, rotate_when_rotating_after_now)
{
    constexpr uint32_t kRotationHour = MAX_HOUR;
    constexpr uint32_t kRotationMinute = MAX_MINUTE;
    constexpr uint32_t kDays = 10;

    test_rotate(test_info_, kRotationHour, kRotationMinute, kDays);
}

TEST_F(TestDailyFileSink, rotate_when_existing_files)
{
    constexpr uint32_t kRotationHour = MAX_HOUR;
    constexpr uint32_t kRotationMinute = MAX_MINUTE;
    constexpr uint32_t kDays = 10;

    test_rotate(test_info_, kRotationHour, kRotationMinute, kDays);
}

TEST_F(TestDailyFileSink, delete_when_no_existing_files)
{
    constexpr uint32_t kMaxFiles = 5;
    constexpr uint32_t kExistFiles = 0;
    constexpr uint32_t kRotationDays = 10;

    test_rotate_and_delete(test_info_, kMaxFiles, kExistFiles, kRotationDays);
}

TEST_F(TestDailyFileSink, delete_when_existing_files)
{
    constexpr uint32_t kMaxFiles = 5;
    constexpr uint32_t kExistFiles = 5;
    constexpr uint32_t kRotationDays = 10;

    test_rotate_and_delete(test_info_, kMaxFiles, kExistFiles, kRotationDays);
}
}  // namespace logging_test
