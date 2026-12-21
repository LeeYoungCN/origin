/**
 * @file date_time_test_util.cpp
 * @brief test_date_time_utils_common 测试。
 */
#include "detail/date_time_test_util.h"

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

namespace {

// 越界 tm_mon/tm_wday 交给 put_time 属于未定义行为（Windows 输出空串/'-'，
// Linux/Apple 输出 '?' 或回绕数字），这里先按实现契约替换成平台无关的预期。
std::string make_expected_format(
    std::string_view format, bool month_invalid, bool wday_invalid, uint32_t month, uint32_t millis)
{
    std::string out;
    out.reserve(format.size());
    for (size_t i = 0; i < format.size(); ++i) {
        if (format[i] != '%') {
            out.push_back(format[i]);
            continue;
        }
        if (i + 1 >= format.size()) {
            out.push_back('%');
            break;
        }
        const char spec = format[++i];
        if (spec == '%') {
            out.append("%%");
            continue;
        }
        if (spec == '3' && i + 1 < format.size() && format[i + 1] == 'f') {
            ++i;
            char buf[16] = {};
            std::snprintf(buf, sizeof(buf), "%03u", millis);
            out.append(buf);
            continue;
        }
        if (month_invalid && (spec == 'B' || spec == 'b' || spec == 'h')) {
            out.push_back('?');
            continue;
        }
        if (month_invalid && spec == 'm') {
            char buf[16] = {};
            std::snprintf(buf, sizeof(buf), "%02u", month);
            out.append(buf);
            continue;
        }
        if (wday_invalid && (spec == 'A' || spec == 'a')) {
            out.push_back('?');
            continue;
        }
        out.push_back('%');
        out.push_back(spec);
    }
    return out;
}

}  // namespace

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

    const bool month_invalid = time_info.tm_mon < 0 || time_info.tm_mon > 11;
    const bool wday_invalid = time_info.tm_wday < 0 || time_info.tm_wday > 6;
    if (month_invalid) {
        time_info.tm_mon = 0;
    }
    if (wday_invalid) {
        time_info.tm_wday = 0;
    }
    const std::string expected_format = make_expected_format(
        format, month_invalid, wday_invalid, date_time.month, date_time.millis);

    char buffer_std[kMaxTimeStrLen] = {'\0'};
    auto size_std = std::strftime(buffer_std, length, expected_format.c_str(), &time_info);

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

    const bool month_invalid = time_info.tm_mon < 0 || time_info.tm_mon > 11;
    const bool wday_invalid = time_info.tm_wday < 0 || time_info.tm_wday > 6;
    if (month_invalid) {
        time_info.tm_mon = 0;
    }
    if (wday_invalid) {
        time_info.tm_wday = 0;
    }
    const std::string expected_format = make_expected_format(
        format, month_invalid, wday_invalid, date_time.month, date_time.millis);

    std::stringstream ss;
    ss << std::put_time(&time_info, expected_format.c_str());

    EXPECT_EQ(ss.str().size(), utils_str.size());

    if (!utils_str.empty()) {
        compare_string(date_time, ss.str(), utils_str);
    }
}

}  // namespace utils_test::date_time_test
