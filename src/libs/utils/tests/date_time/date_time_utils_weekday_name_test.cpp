/**
 * @file date_time_utils_weekday_name_test.cpp
 * @brief 星期名称接口测试。
 */

#include "gtest/gtest.h"

#include <cstdint>
#include <string_view>

#include "origin/common/constants/date_time_constants.h"

#include "origin/date_time/date_time.h"

using namespace origin::date_time;

namespace utils_test::date_time_test {
TEST(DateTimeUtilsWeekdayNameTest, WeekdayNameRange)
{
    for (uint32_t i = kMinWeekday; i < kMaxWeekday + 2; i++) {
        const std::string_view full = get_weekday_full_name(i);
        const std::string_view abbr = get_weekday_abbr_name(i);
        if (i >= kMinWeekday && i <= kMaxWeekday) {
            EXPECT_FALSE(full.empty());
            EXPECT_FALSE(abbr.empty());
        } else {
            EXPECT_TRUE(full.empty());
            EXPECT_TRUE(abbr.empty());
        }
    }
}

}  // namespace utils_test::date_time_test
