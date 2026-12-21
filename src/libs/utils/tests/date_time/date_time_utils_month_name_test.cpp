/**
 * @file date_time_utils_month_name_test.cpp
 * @brief 月份名称接口测试。
 */

#include "gtest/gtest.h"

#include <cstdint>
#include <string_view>

#include "origin/common/constants/date_time_constants.h"

#include "origin/date_time/date_time.h"

using namespace origin::date_time;

namespace utils_test::date_time_test {
TEST(DateTimeUtilsMonthNameTest, MonthNameRange)
{
    for (uint32_t i = kMinMonth - 1; i < kMaxMonth + 2; i++) {
        const std::string_view full = get_month_full_name(i);
        const std::string_view abbr = get_month_abbr_name(i);
        if (i >= kMinMonth && i <= kMaxMonth) {
            EXPECT_FALSE(full.empty());
            EXPECT_FALSE(abbr.empty());
        } else {
            EXPECT_TRUE(full.empty());
            EXPECT_TRUE(abbr.empty());
        }
    }
}

}  // namespace utils_test::date_time_test
