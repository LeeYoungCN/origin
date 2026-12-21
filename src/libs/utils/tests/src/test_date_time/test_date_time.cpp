/**
 * @file test_date_time_utils.cpp
 * @brief test_date_time_utils 测试。
 */

#include "gtest/gtest.h"

#include <cstdint>
#include <string_view>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/date_time_constants.h"
#include "origin/common/types/date_time_types.h"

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

TEST(TimestampAndDateTimeStTest, TimestampRoundTrip)
{
    for (uint32_t i = 0; i < 100; i++) {
        TimestampMs now_time = get_now_timestamp_ms();
        DateTimeSt now_date_time{};
        ASSERT_EQ(timestamp_to_date_time(now_time, TimeZone::Local, now_date_time),
                  ERR_COMM_SUCCESS);
        TimestampMs back_time = 0;
        ASSERT_EQ(date_time_to_timestamp(now_date_time, back_time), ERR_COMM_SUCCESS);
        EXPECT_EQ(back_time, now_time);
        sleep_ms(10);
    }
}

}  // namespace utils_test::date_time_test
