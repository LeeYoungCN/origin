/**
 * @file date_time_utils_timestamp_str_test.cpp
 * @brief format_time_string 对时间戳的格式化测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <string_view>

#include "origin/common/constants/date_time_constants.h"
#include "origin/common/types/date_time_types.h"

#include "origin/date_time/date_time.h"

#include "detail/date_time_test_util.h"

namespace utils_test::date_time_test {

using namespace origin::date_time;

class DateTimeUtilsTimestampStrTest : public ::testing::TestWithParam<std::string_view> {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};
};

TEST_P(DateTimeUtilsTimestampStrTest, TimestampMs)
{
    const auto& format = GetParam();
    TimestampMs const curr_ts = get_now_timestamp_ms();
    test_time_string(format, curr_ts);
}

INSTANTIATE_TEST_SUITE_P(Format,
                         DateTimeUtilsTimestampStrTest,
                         testing::Values(kDefaultTimeFmt,
                                         "%Y-%m-%d %H:%M:%S %B",
                                         "%Y-%m-%d %H:%M:%S %b",
                                         "%Y-%m-%d %H:%M:%S %A",
                                         "%Y-%m-%d%H:%M:%S %a",
                                         "%Y%m%d%H%M%S%A%a%B%b",
                                         "%y-%m-%d%H:%M:%S",
                                         "%Y-%m-%d %H:%M:%S",
                                         "%Y%m%d%H%M%S",
                                         "%Y%m%d%H%M%S%%",
                                         "%%%%Y",
                                         "asdffsfsaf...."));

}  // namespace utils_test::date_time_test
