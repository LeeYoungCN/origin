/**
 * @file test_date_time_utils_common.cpp
 * @brief test_date_time_utils_common 测试。
 */
#include "test_date_time_common.h"

#include "origin/common/common_error_code.h"
#include "origin/common/macros/compiler.h"
#include "origin/common/types/error_code_types.h"

#if OS_WINDOWS
// NOLINTNEXTLINE(misc-include-cleaner): SDK 窄头文件的平台宏由 windows.h 建立
#include <windows.h>
#endif
#include "gtest/gtest.h"

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>

#include "origin/common/constants/date_time_constants.h"
#include "origin/common/types/date_time_types.h"

#include "origin/date_time/date_time.h"

namespace utils_test::date_time_test {

using namespace origin::date_time;

tm timestamp_to_time_info(TimestampMs ts)
{
    auto timer = static_cast<std::time_t>(ts / kMillisPerSec);
    std::tm time_info{};

#if OS_WINDOWS
    localtime_s(&time_info, &timer);
#else
    localtime_r(&timer, &time_info);
#endif
    return time_info;
}

void compare_string(const DateTimeSt& date_time,
                    std::string std_time_str,
                    const std::string& utils_time_str)
{
    char buffer[4];  // 3位数字 + 终止符
    snprintf(buffer, sizeof(buffer), "%03d", date_time.millis);
    std::string three_digit = buffer;
    std::string place_holder(kMillisPlaceholder);
    size_t pos = 0;
    // 替换所有%3f占位符
    while ((pos = std_time_str.find(place_holder, pos)) != std::string::npos) {
        std_time_str.replace(pos, place_holder.length(), three_digit);
        pos += three_digit.length();  // 跳过已替换部分，避免重复替换
    }
    EXPECT_EQ(std_time_str, utils_time_str);
}

void test_time_buffer(const std::string_view& format, uint32_t length, TimestampMs timestamp)
{
    DateTimeSt date_time{};
    ASSERT_EQ(local_date_time(timestamp, date_time), ERR_COMM_SUCCESS);
    auto time_info = timestamp_to_time_info(timestamp);
    test_time_buffer(format, length, time_info, date_time);
}

void test_time_buffer(const std::string_view& format,
                      uint32_t length,
                      std::tm time_info,
                      const DateTimeSt& date_time)
{
    char buffer_utils[kMaxTimeStrLen] = {'\0'};
    size_t size_utils = 0;
    const ErrorCode rc = format_time_buffer(buffer_utils, length, date_time, format, size_utils);
    if (size_utils > 0) {
        ASSERT_EQ(rc, ERR_COMM_SUCCESS);
    } else {
        EXPECT_NE(rc, ERR_COMM_SUCCESS);
    }

    char buffer_std[kMaxTimeStrLen] = {'\0'};
    auto size_std = std::strftime(buffer_std, length, format.data(), &time_info);

    EXPECT_EQ(size_std, size_utils);

    if (size_utils > 0) {
        compare_string(date_time, buffer_std, buffer_utils);
    }
}

void test_time_string(const std::string_view& format, TimestampMs timestamp)
{
    DateTimeSt date_time{};
    ASSERT_EQ(local_date_time(timestamp, date_time), ERR_COMM_SUCCESS);
    auto time_info = timestamp_to_time_info(timestamp);
    test_time_string(format, time_info, date_time);
}

void test_time_string(const std::string_view& format,
                      std::tm time_info,
                      const DateTimeSt& date_time)
{
    std::string utils_str;
    ASSERT_EQ(format_time_string(date_time, format, utils_str), ERR_COMM_SUCCESS);
    std::stringstream ss;
    ss << std::put_time(&time_info, format.data());

    EXPECT_EQ(ss.str().size(), utils_str.size());

    if (!utils_str.empty()) {
        compare_string(date_time, ss.str(), utils_str);
    }
}

}  // namespace utils_test::date_time_test
