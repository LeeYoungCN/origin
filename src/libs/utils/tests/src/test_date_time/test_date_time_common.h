/**
 * @file test_date_time_common.h
 * @brief test_date_time_utils_common 测试。
 */

#ifndef TEST_UTILS_TEST_DATE_TIME_UTILS_COMMON_H
#define TEST_UTILS_TEST_DATE_TIME_UTILS_COMMON_H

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
#endif  // TEST_UTILS_TEST_DATE_TIME_UTILS_COMMON_H
