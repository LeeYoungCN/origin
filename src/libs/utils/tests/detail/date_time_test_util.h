/**
 * @file date_time_test_util.h
 * @brief 日期时间测试辅助。
 */

#ifndef UTILS_TESTS_DETAIL_DATE_TIME_TEST_UTIL_H
#define UTILS_TESTS_DETAIL_DATE_TIME_TEST_UTIL_H

#include <cstdint>
#include <ctime>
#include <string_view>

#include "origin/common/types/date_time_types.h"

namespace utils_test::date_time_test {

std::tm timestamp_to_time_info(TimestampMs ts);

void test_time_buffer(const std::string_view& format, uint32_t length, TimestampMs timestamp);

void test_time_buffer(const std::string_view& format,
                      uint32_t length,
                      std::tm time_info,
                      const DateTimeSt& date_time);

void test_time_string(const std::string_view& format, TimestampMs timestamp);

void test_time_string(const std::string_view& format,
                      std::tm time_info,
                      const DateTimeSt& date_time);
}  // namespace utils_test::date_time_test
#endif  // UTILS_TESTS_DETAIL_DATE_TIME_TEST_UTIL_H
