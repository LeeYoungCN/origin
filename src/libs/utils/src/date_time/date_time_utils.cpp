/**
 * @file date_time_utils.cpp
 * @brief date_time_utils 实现。
 */
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/macros/compiler.h"

#include "origin/date_time/date_time.h"

#if OS_WINDOWS
// NOLINTNEXTLINE(misc-include-cleaner): SDK 窄头文件的平台宏由 windows.h 建立
#include <windows.h>

#include <corecrt.h>
#include <minwindef.h>
#include <synchapi.h>
#include <sysinfoapi.h>

#else
#include <cerrno>
#include <chrono>
#include <thread>
#endif  // OS_WINDOWS

#include <cstdint>
#include <ctime>

#include "origin/common/constants/date_time_constants.h"
#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"

namespace {
using namespace origin::date_time;
#if OS_WINDOWS
#endif  // OS_WINDOWS

bool safe_localtime(time_t timer, tm& time_info)
{
#if OS_WINDOWS
    // Windows 使用 localtime_s
    if (auto err = localtime_s(&time_info, &timer); err != 0) {
        // 特别处理负数时间戳的错误提示
        if (timer < 0) {
            ORIGIN_DEBUG_WARN(
                "localtime_s may not support negative. time: {}, err: {}", timer, err);
        } else {
            ORIGIN_DEBUG_ERROR("localtime_s time failed. {}, err: {}", timer, err);
        }
        return false;
    }
#else
    // Linux/macOS 使用 localtime_r
    if (localtime_r(&timer, &time_info) == nullptr) {
        ORIGIN_DEBUG_ERROR("localtime_r time failed. {}, errno: {}", timer, errno);
        return false;
    }
#endif
    return true;
}

bool safe_gmtime(time_t timer, tm& time_info)
{
#if OS_WINDOWS
    // Windows下使用gmtime_s，增加负数时间戳检查
    if (errno_t err = gmtime_s(&time_info, &timer); err != 0) {
        // 针对负数时间戳的错误做特殊提示
        if (timer < 0) {
            ORIGIN_DEBUG_WARN("gmtime_s may not support negative time: {}, err: {}", timer, err);
        } else {
            ORIGIN_DEBUG_ERROR("gmtime_s time failed. {}, err: {}", timer, err);
        }
        return false;
    }
#else
    // Linux/macOS使用gmtime_r（对负数时间戳支持更完善）
    if (gmtime_r(&timer, &time_info) == nullptr) {
        ORIGIN_DEBUG_ERROR("gmtime_r time failed. {}, errno: {}.", timer, errno);
        return false;
    }
#endif
    return true;
}

void std_tm_2_date_time_st(const std::tm time_info, int32_t millis, DateTimeSt& date_time)
{
    date_time.year = static_cast<uint32_t>(kDateTimeStartYear + time_info.tm_year);
    date_time.month = static_cast<uint32_t>(kDateTimeStartMonth + time_info.tm_mon);
    date_time.day = static_cast<uint32_t>(time_info.tm_mday);
    date_time.hour = static_cast<uint32_t>(time_info.tm_hour);
    date_time.minute = static_cast<uint32_t>(time_info.tm_min);
    date_time.second = static_cast<uint32_t>(time_info.tm_sec);
    date_time.millis = static_cast<uint32_t>(millis);
    date_time.wday = static_cast<uint32_t>(time_info.tm_wday);
    date_time.yday = static_cast<uint32_t>(time_info.tm_yday);
}

void date_time_st_to_std_tm(const DateTimeSt& date_time, std::tm& time_info)
{
    time_info.tm_year = static_cast<int32_t>(date_time.year - kDateTimeStartYear);
    time_info.tm_mon = static_cast<int32_t>(date_time.month - kDateTimeStartMonth);
    time_info.tm_mday = static_cast<int32_t>(date_time.day);
    time_info.tm_hour = static_cast<int32_t>(date_time.hour);
    time_info.tm_min = static_cast<int32_t>(date_time.minute);
    time_info.tm_sec = static_cast<int32_t>(date_time.second);
    time_info.tm_wday = static_cast<int32_t>(date_time.wday);
    time_info.tm_yday = static_cast<int32_t>(date_time.yday);
}

}  // namespace

namespace origin::date_time {

TimestampMs get_now_timestamp_ms()
{
#if OS_WINDOWS
    FILETIME ft;
    // 获取当前系统时间，以FILETIME格式存储（从Windows纪元1601-01-01 00:00:00开始的100纳秒间隔数）
    GetSystemTimeAsFileTime(&ft);

    // 将FILETIME的高低位 DWORD 合并为64位无符号整数，得到完整的100纳秒单位时间戳
    constexpr int kFiletimeHighShiftBits = 32;  // FILETIME高32位左移位数
    int64_t const file_time =
        (static_cast<int64_t>(ft.dwHighDateTime) << kFiletimeHighShiftBits) | ft.dwLowDateTime;

    // 转换为Unix时间戳（毫秒级）：
    // 1. 先将100纳秒单位转换为毫秒（除以10000，因1毫秒=10000×100纳秒）
    // 2. 减去Windows纪元到Unix纪元（1970-01-01 00:00:00）的毫秒差值，得到标准Unix时间戳
    return file_time / kHundredNanosecondsPerMillisecond  // 转换为毫秒
           - kWindowsEpochToUnixEpochMs;                  // 校正到Unix纪元

#else
    std::chrono::time_point const now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    return static_cast<TimestampMs>(ms.count());
#endif
}

ErrorCode get_now_date_time(DateTimeSt& out)
{
    return timestamp_to_date_time(get_now_timestamp_ms(), TimeZone::Local, out);
}

DateTimeSt get_now_date_time()
{
    DateTimeSt out{};
    (void)get_now_date_time(out);
    return out;
}

ErrorCode local_date_time(TimestampMs timestamp, DateTimeSt& out)
{
    return timestamp_to_date_time(timestamp, TimeZone::Local, out);
}

ErrorCode utc_date_time(TimestampMs timestamp, DateTimeSt& out)
{
    return timestamp_to_date_time(timestamp, TimeZone::Utc, out);
}

ErrorCode timestamp_to_date_time(TimestampMs timestamp, TimeZone time_zone, DateTimeSt& out)
{
    const auto timer = static_cast<std::time_t>(timestamp / kMillisPerSec);
    const auto millis = static_cast<int32_t>(timestamp % kMillisPerSec);

    std::tm time_info{};
    bool result = false;
    switch (time_zone) {
        case TimeZone::Utc:
            result = safe_gmtime(timer, time_info);
            break;
        case TimeZone::Local:
        default:
            result = safe_localtime(timer, time_info);
    }

    if (!result) {
        const ErrorCode code = ERR_DATE_TIME_TIMESTAMP_INVALID;
        ORIGIN_DEBUG_ERROR("Get time info failed. zone: {}, msg: {}.",
                           get_time_zone_string(time_zone),
                           get_error_message(code));
        out = DateTimeSt{};
        return code;
    }

    std_tm_2_date_time_st(time_info, millis, out);
    return ERR_COMM_SUCCESS;
}

ErrorCode date_time_to_timestamp(const DateTimeSt& date_time, TimestampMs& out)
{
    std::tm tm{};
    date_time_st_to_std_tm(date_time, tm);
    std::time_t const sec_stamp = std::mktime(&tm);
    if (sec_stamp == -1) {
        out = -1;
        return ERR_DATE_TIME_TIMESTAMP_INVALID;
    }
    out = static_cast<TimestampMs>(sec_stamp) * kMillisPerSec + date_time.millis;
    return ERR_COMM_SUCCESS;
}

DateTimeSt local_date_time(TimestampMs timestamp)
{
    DateTimeSt out{};
    (void)local_date_time(timestamp, out);
    return out;
}

DateTimeSt utc_date_time(TimestampMs timestamp)
{
    DateTimeSt out{};
    (void)utc_date_time(timestamp, out);
    return out;
}

DateTimeSt timestamp_to_date_time(TimestampMs timestamp, TimeZone time_zone)
{
    DateTimeSt out{};
    (void)timestamp_to_date_time(timestamp, time_zone, out);
    return out;
}

TimestampMs date_time_to_timestamp(const DateTimeSt& date_time)
{
    TimestampMs out = -1;
    (void)date_time_to_timestamp(date_time, out);
    return out;
}

DurationMs diff_timestamp(TimestampMs x, TimestampMs y)
{
    return x - y;
}

DurationMs diff_date_time(const DateTimeSt& x, const DateTimeSt& y)
{
    TimestampMs x_timestamp = 0;
    TimestampMs y_timestamp = 0;
    if (date_time_to_timestamp(x, x_timestamp) != ERR_COMM_SUCCESS ||
        date_time_to_timestamp(y, y_timestamp) != ERR_COMM_SUCCESS) {
        return 0;
    }
    return x_timestamp - y_timestamp;
}

void sleep_ms(DurationMs ms)
{
#if OS_WINDOWS
    ::Sleep(static_cast<DWORD>(ms));
#else
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
#endif
}

}  // namespace origin::date_time
