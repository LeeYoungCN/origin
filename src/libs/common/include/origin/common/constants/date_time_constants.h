/**
 * @file date_time_constants.h
 * @brief 时间相关常量。
 */

#pragma once
#ifndef COMMON_CONSTANTS_DATE_TIME_CONSTANTS_H
#define COMMON_CONSTANTS_DATE_TIME_CONSTANTS_H

#include <cstdint>

#include "origin/common/types/date_time_types.h"

namespace origin::date_time {

[[maybe_unused]] constexpr int32_t kDateTimeStartYear = 1900;
[[maybe_unused]] constexpr int32_t kDateTimeStartMonth = 1;

// 1970-01-01 00:00:00 UTC对应的时间戳（毫秒）
[[maybe_unused]] constexpr TimestampMs kUnixEpochMs = 0;

// 纪元年份（Unix时间戳起始年份）
// EPOCH（通常译为 “纪元” 或 “时间起点”）指的是时间戳计数的起始点，是用于统一时间计算的基准时间。
[[maybe_unused]] constexpr int32_t kEpochYear = 1970;
[[maybe_unused]] constexpr int32_t kEpochMonth = 1;   // 1月（注意：部分API使用0-based月份）
[[maybe_unused]] constexpr int32_t kEpochDay = 1;     // 1日
[[maybe_unused]] constexpr int32_t kEpochHour = 0;    // 0时
[[maybe_unused]] constexpr int32_t kEpochMinute = 0;  // 0分
[[maybe_unused]] constexpr int32_t kEpochSecond = 0;  // 0秒

// Windows FILETIME 与 Unix 时间戳的转换常量
// FILETIME从1601-01-01开始，与Unix纪元的差值（毫秒）
// 计算方式: (1970-1601)年的总毫秒数 = 369年 * 365天 + 89个闰年天数
// 369*365=134,685 + 89=134,774天 * 86,400秒/天 = 11,644,473,600秒
// 转换为毫秒: 11,644,473,600 * 1000 = 11,644,473,600,000
[[maybe_unused]] constexpr int64_t kWindowsEpochToUnixEpochMs = 11644473600000ULL;
[[maybe_unused]] constexpr int64_t kHundredNanosecondsPerMillisecond = 10000;

// 增加纪元时间戳常量，便于直接使用
[[maybe_unused]] constexpr int64_t kUnixEpochTimestampSec = 0;       // 纪元时间的秒级时间戳
[[maybe_unused]] constexpr int64_t kUnixEpochTimestampMs = 0;        // 纪元时间的毫秒级时间戳
[[maybe_unused]] constexpr int64_t kWindowsEpochTimestamp100Ns = 0;  // Windows纪元的100纳秒级时间戳

[[maybe_unused]] constexpr const char* kDefaultTimeFmt = "%Y-%m-%d %H:%M:%S";
[[maybe_unused]] constexpr const char* kMillisPlaceholder = "%3f";
[[maybe_unused]] constexpr const char* kDefaultTimeFmtMs = "%Y-%m-%d %H:%M:%S.%3f";
[[maybe_unused]] constexpr uint32_t kMaxTimeStrLen = 256;

[[maybe_unused]] constexpr int64_t kMicrosPerMilli = 1000;
[[maybe_unused]] constexpr int64_t kMillisPerSec = 1000;
[[maybe_unused]] constexpr int64_t kSecPerMinute = 60;
[[maybe_unused]] constexpr int64_t kMinutePerHour = 60;
[[maybe_unused]] constexpr int64_t kHourPerDay = 24;

[[maybe_unused]] constexpr int64_t kMicrosPerSec = kMillisPerSec * kMicrosPerMilli;

[[maybe_unused]] constexpr int64_t kMillisPerMinute = kMillisPerSec * kSecPerMinute;
[[maybe_unused]] constexpr int64_t kMillisPerHour = kMillisPerMinute * kMinutePerHour;
[[maybe_unused]] constexpr int64_t kMillisPerDay = kMillisPerHour * kHourPerDay;

[[maybe_unused]] constexpr uint32_t kMonthsPerYear = 12;
[[maybe_unused]] constexpr uint32_t kMinMonth = 1;
[[maybe_unused]] constexpr uint32_t kMaxMonth = 12;

[[maybe_unused]] constexpr uint32_t kDaysPerWeek = 7;
[[maybe_unused]] constexpr uint32_t kMinWeekday = 0;
[[maybe_unused]] constexpr uint32_t kMaxWeekday = 6;

[[maybe_unused]] constexpr uint32_t kMinMinute = 0;
[[maybe_unused]] constexpr uint32_t kMaxMinute = 59;

[[maybe_unused]] constexpr uint32_t kMinHour = 0;
[[maybe_unused]] constexpr uint32_t kMaxHour = 23;

}  // namespace origin::date_time

#endif  // COMMON_CONSTANTS_DATE_TIME_CONSTANTS_H
