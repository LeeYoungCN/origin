/**
 * @file timestamp_and_date_time_st_test.cpp
 * @brief 时间戳与 DateTimeSt 互转测试。
 */

#include "gtest/gtest.h"

#include <cstdint>

#include "origin/common/common_error_code.h"
#include "origin/common/types/date_time_types.h"

#include "origin/date_time/date_time.h"

using namespace origin::date_time;

namespace utils_test::date_time_test {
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
