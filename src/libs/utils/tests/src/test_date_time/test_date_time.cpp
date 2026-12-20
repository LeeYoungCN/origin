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
TEST(TestDateTimeUtilsMonthName, case)
{
    for (uint32_t i = MIN_MONTH - 1; i < MAX_MONTH + 2; i++) {
        const std::string_view full = get_month_full_name(i);
        const std::string_view abbr = get_month_abbr_name(i);
        if (i >= MIN_MONTH && i <= MAX_MONTH) {
            EXPECT_FALSE(full.empty());
            EXPECT_FALSE(abbr.empty());
        } else {
            EXPECT_TRUE(full.empty());
            EXPECT_TRUE(abbr.empty());
        }
    }
}

TEST(TestDateTimeUtilsWeekdayName, case)
{
    for (uint32_t i = MIN_WEEKDAY; i < MAX_WEEKDAY + 2; i++) {
        const std::string_view full = get_weekday_full_name(i);
        const std::string_view abbr = get_weekday_abbr_name(i);
        if (i >= MIN_WEEKDAY && i <= MAX_WEEKDAY) {
            EXPECT_FALSE(full.empty());
            EXPECT_FALSE(abbr.empty());
        } else {
            EXPECT_TRUE(full.empty());
            EXPECT_TRUE(abbr.empty());
        }
    }
}

TEST(TestTimestampAndDateTimeSt, case)
{
    for (uint32_t i = 0; i < 100; i++) {
        TimestampMs nowTime = get_now_timestamp_ms();
        DateTimeSt nowDateTime{};
        ASSERT_EQ(timestamp_to_date_time(nowTime, TimeZone::LOCAL, nowDateTime), ERR_COMM_SUCCESS);
        TimestampMs backTime = 0;
        ASSERT_EQ(date_time_to_timestamp(nowDateTime, backTime), ERR_COMM_SUCCESS);
        EXPECT_EQ(backTime, nowTime);
        sleep_ms(10);
    }
}

}  // namespace utils_test::date_time_test
