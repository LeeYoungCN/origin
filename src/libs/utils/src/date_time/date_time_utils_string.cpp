/**
 * @file date_time_utils_string.cpp
 * @brief 时间格式化与名称查询实现。
 */
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <iterator>
#include <string>
#include <string_view>

#include "origin/common/constants/date_time_constants.h"
#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"

#include "origin/date_time/date_time.h"

namespace {
// 星期英文名称（全程）
// 索引0-6对应：星期日-星期六
const std::array<std::string_view, 7> weekday_full_names = {
    "Sunday",     // 星期日
    "Monday",     // 星期一
    "Tuesday",    // 星期二
    "Wednesday",  // 星期三
    "Thursday",   // 星期四
    "Friday",     // 星期五
    "Saturday"    // 星期六
};

// 星期英文名称（简称）
// 索引0-6对应：星期日-星期六
const std::array<std::string_view, 7> weekday_abbr_names = {
    "Sun",  // 星期日
    "Mon",  // 星期一
    "Tue",  // 星期二
    "Wed",  // 星期三
    "Thu",  // 星期四
    "Fri",  // 星期五
    "Sat"   // 星期六
};

// 月份英文名称（全程）
// 索引0-11对应：一月-十二月
const std::array<std::string_view, 12> month_full_names = {
    "January",    // 一月
    "February",   // 二月
    "March",      // 三月
    "April",      // 四月
    "May",        // 五月
    "June",       // 六月
    "July",       // 七月
    "August",     // 八月
    "September",  // 九月
    "October",    // 十月
    "November",   // 十一月
    "December"    // 十二月
};

// 月份英文名称（简称）
// 索引0-11对应：一月-十二月
const std::array<std::string_view, 12> month_abbr_names = {
    "Jan",  // 一月
    "Feb",  // 二月
    "Mar",  // 三月
    "Apr",  // 四月
    "May",  // 五月
    "Jun",  // 六月
    "Jul",  // 七月
    "Aug",  // 八月
    "Sep",  // 九月
    "Oct",  // 十月
    "Nov",  // 十一月
    "Dec"   // 十二月
};

}  // namespace

namespace origin::date_time {

std::string_view get_month_full_name(uint32_t month)
{
    if (month < kMinMonth || month > kMaxMonth) {
        ORIGIN_DEBUG_ERROR(
            "Month invalid out of range [{}, {}]. month: {}.", kMinMonth, kMaxMonth, month);
        return {};
    }
    return month_full_names.at(month - kMinMonth);
}

std::string_view get_month_abbr_name(uint32_t month)
{
    if (month < kMinMonth || month > kMaxMonth) {
        ORIGIN_DEBUG_ERROR(
            "Month invalid out of range [{}, {}]. month: {}.", kMinMonth, kMaxMonth, month);
        return {};
    }
    return month_abbr_names.at(month - kMinMonth);
}

std::string_view get_weekday_full_name(uint32_t weekday)
{
    if (weekday < kMinWeekday || weekday > kMaxWeekday) {
        ORIGIN_DEBUG_ERROR("Weekday invalid out of range [{}, {}]. weekday: {}.",
                           kMinWeekday,
                           kMaxWeekday,
                           weekday);
        return {};
    }
    return weekday_full_names.at(weekday);
}

std::string_view get_weekday_abbr_name(uint32_t weekday)
{
    if (weekday < kMinWeekday || weekday > kMaxWeekday) {
        ORIGIN_DEBUG_ERROR("Weekday invalid out of range [{}, {}]. weekday: {}.",
                           kMinWeekday,
                           kMaxWeekday,
                           weekday);
        return {};
    }
    return weekday_abbr_names.at(weekday);
}

ErrorCode format_time_string(TimestampMs timestamp,
                             const std::string_view& format,
                             TimeZone time_zone,
                             std::string& out)
{
    out.clear();
    return append_time_string(out, timestamp, format, time_zone);
}

ErrorCode format_time_string(const DateTimeSt& date_time,
                             const std::string_view& format,
                             std::string& out)
{
    out.clear();
    return append_time_string(out, date_time, format);
}

std::string format_time_string(TimestampMs timestamp,
                               const std::string_view& format,
                               TimeZone time_zone)
{
    std::string out;
    (void)format_time_string(timestamp, format, time_zone, out);
    return out;
}

std::string format_time_string(const DateTimeSt& date_time, const std::string_view& format)
{
    std::string out;
    (void)format_time_string(date_time, format, out);
    return out;
}

ErrorCode append_time_string(std::string& time_string,
                             TimestampMs timestamp,
                             const std::string_view& format,
                             TimeZone time_zone)
{
    DateTimeSt date_time{};
    const ErrorCode rc = timestamp_to_date_time(timestamp, time_zone, date_time);
    if (rc != ERR_COMM_SUCCESS) {
        return rc;
    }
    return append_time_string(time_string, date_time, format);
}

ErrorCode append_time_string(std::string& time_string,
                             const DateTimeSt& date_time,
                             const std::string_view& format)
{
    size_t format_idx = 0;

    auto insert_string = [&](const std::string_view& name) -> void {
        std::string_view insert_name = name.empty() ? "?" : name;
        std::format_to(std::back_inserter(time_string), "{}", insert_name);
    };

    for (; format_idx < format.length(); format_idx++) {
        if (format[format_idx] != '%') {
            time_string.append(std::string_view(format.data() + format_idx, 1));
            continue;
        }
        format_idx++;
        if (format_idx >= format.length()) {
            time_string.append("%");
            break;
        }

        switch (format[format_idx]) {
            case 'Y':
                std::format_to(std::back_inserter(time_string), "{:04}", date_time.year);
                break;
            case 'y':
                std::format_to(std::back_inserter(time_string), "{:02}", date_time.year % 100);
                break;
            case 'm':
                std::format_to(std::back_inserter(time_string), "{:02}", date_time.month);
                break;
            case 'd':
                std::format_to(std::back_inserter(time_string), "{:02}", date_time.day);
                break;
            case 'H':
                std::format_to(std::back_inserter(time_string), "{:02}", date_time.hour);
                break;
            case 'M':
                std::format_to(std::back_inserter(time_string), "{:02}", date_time.minute);
                break;
            case 'S':
                std::format_to(std::back_inserter(time_string), "{:02}", date_time.second);
                break;
            case 'B':  // 完整月份名称
                insert_string(get_month_full_name(date_time.month));
                break;
            case 'b':  // 缩写月份名称
            case 'h':  // 缩写月份名称
                insert_string(get_month_abbr_name(date_time.month));
                break;
            case 'A':  // 完整星期名称
                insert_string(get_weekday_full_name(date_time.wday));
                break;
            case 'a':  // 缩写星期名称
                insert_string(get_weekday_abbr_name(date_time.wday));
                break;
            case '%':
                time_string.append("%");
                break;
            case '3':
                if (format_idx + 1 < format.length() && format[format_idx + 1] == 'f') {
                    format_idx++;
                    std::format_to(std::back_inserter(time_string), "{:03}", date_time.millis);
                } else {
                    time_string.append(std::string_view(format.data() + format_idx - 1, 1));
                }
                break;
            default:
                time_string.append(std::string_view(format.data() + format_idx - 1, 1));
                break;
        }
    }

    return ERR_COMM_SUCCESS;
}

ErrorCode format_time_buffer_impl(char* buffer,
                                  size_t buffer_size,
                                  const DateTimeSt& date_time,
                                  const std::string_view& format,
                                  size_t& out_len)
{
    out_len = 0;
    if (buffer == nullptr || buffer_size == 0) {
        ORIGIN_DEBUG_ERROR("Invalid param!");
        return ERR_COMM_PARAM_INVALID;
    }
    size_t format_idx = 0;
    size_t buffer_idx = 0;

    //  lambda函数：将数字按指定长度写入缓冲区（自动补前导零）
    //  @param number    待写入的数字（如月份1 → 01）
    //  @param number_len 数字固定长度（如2位、3位）
    //  @return 成功返回true；缓冲区不足返回false
    auto insert_date_time_number = [&](uint32_t number, size_t number_len) -> bool {
        uint32_t tmp = number;
        if (buffer_idx + number_len >= buffer_size) {
            ORIGIN_DEBUG_ERROR("Failed to insert number: %lu", number);
            return false;
        }

        size_t curr_idx = buffer_idx + number_len;
        while (curr_idx > buffer_idx) {
            buffer[curr_idx - 1] = static_cast<char>(tmp % 10 + '0');
            tmp = tmp / 10;
            curr_idx--;
        }
        buffer_idx += number_len;
        return true;
    };

    auto insert_string = [&](const std::string_view& name) -> bool {
        std::string_view insert_name = name.empty() ? "?" : name;

        if (buffer_idx + insert_name.length() >= buffer_size) {
            ORIGIN_DEBUG_ERROR("Failed to insert string: {}", insert_name.data());
            return false;
        }

        std::memcpy(buffer + buffer_idx, insert_name.data(), insert_name.size());
        buffer_idx += insert_name.size();
        return true;
    };

    for (; buffer_idx < buffer_size && format_idx < format.length(); format_idx++) {
        if (format[format_idx] != '%') {
            buffer[buffer_idx++] = format[format_idx];
            continue;
        }
        format_idx++;
        if (format_idx >= format.length()) {
            buffer[buffer_idx++] = '%';
            break;
        }
        bool success = true;
        switch (format[format_idx]) {
            case 'Y':
                success = insert_date_time_number(date_time.year, 4);
                break;
            case 'y':
                success = insert_date_time_number(date_time.year, 2);
                break;
            case 'm':
                success = insert_date_time_number(date_time.month, 2);
                break;
            case 'd':
                success = insert_date_time_number(date_time.day, 2);
                break;
            case 'H':
                success = insert_date_time_number(date_time.hour, 2);
                break;
            case 'M':
                success = insert_date_time_number(date_time.minute, 2);
                break;
            case 'S':
                success = insert_date_time_number(date_time.second, 2);
                break;
            case 'B':  // 完整月份名称
                success = insert_string(get_month_full_name(date_time.month));
                break;
            case 'b':  // 缩写月份名称
            case 'h':  // 缩写月份名称
                success = insert_string(get_month_abbr_name(date_time.month));
                break;
            case 'A':  // 完整星期名称
                success = insert_string(get_weekday_full_name(date_time.wday));
                break;
            case 'a':  // 缩写星期名称
                success = insert_string(get_weekday_abbr_name(date_time.wday));
                break;
            case '%':
                buffer[buffer_idx++] = '%';
                break;
            case '3':
                if (format_idx + 1 < format.length() && format[format_idx + 1] == 'f') {
                    format_idx++;
                    success = insert_date_time_number(date_time.millis, 3);
                } else {
                    success = insert_string(std::string_view(format.data() + format_idx - 1, 1));
                }
                break;
            default:
                success = insert_string(std::string_view(format.data() + format_idx - 1, 1));
                break;
        }
        if (!success) {
            break;
        }
    }
    if (format_idx < format.length() || buffer_idx >= buffer_size) {
        ORIGIN_DEBUG_ERROR("Incomplete format processing (remaining: {}), message: {}",
                           format.data() + format_idx,
                           get_error_message(ERR_COMM_BUFFER_OVERFLOW));
        buffer_idx = 0;
        buffer[buffer_idx] = '\0';
        return ERR_COMM_BUFFER_OVERFLOW;
    }

    buffer[buffer_idx] = '\0';
    out_len = buffer_idx;
    return ERR_COMM_SUCCESS;
}

ErrorCode format_time_buffer(char* buffer,
                             size_t buffer_size,
                             TimestampMs timestamp,
                             const std::string_view& format,
                             TimeZone time_zone,
                             size_t& out_len)
{
    DateTimeSt date_time{};
    const ErrorCode rc = timestamp_to_date_time(timestamp, time_zone, date_time);
    if (rc != ERR_COMM_SUCCESS) {
        out_len = 0;
        return rc;
    }
    return format_time_buffer(buffer, buffer_size, date_time, format, out_len);
}

ErrorCode format_time_buffer(char* buffer,
                             size_t buffer_size,
                             const DateTimeSt& date_time,
                             const std::string_view& format,
                             size_t& out_len)
{
    return format_time_buffer_impl(buffer, buffer_size, date_time, format, out_len);
}

size_t format_time_buffer(char* buffer,
                          size_t buffer_size,
                          TimestampMs timestamp,
                          const std::string_view& format,
                          TimeZone time_zone)
{
    size_t out_len = 0;
    (void)format_time_buffer(buffer, buffer_size, timestamp, format, time_zone, out_len);
    return out_len;
}

size_t format_time_buffer(char* buffer,
                          size_t buffer_size,
                          const DateTimeSt& date_time,
                          const std::string_view& format)
{
    size_t out_len = 0;
    (void)format_time_buffer(buffer, buffer_size, date_time, format, out_len);
    return out_len;
}

}  // namespace origin::date_time
