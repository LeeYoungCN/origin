/**
 * @file date_time_st_format_time_string_test.cpp
 * @brief format_time_string 对 DateTimeSt 的格式化测试。
 */
#if defined(__linux__) || defined(__APPLE__)
#include "gtest/gtest.h"

#include <cstdint>
#include <ctime>
#include <string_view>
#include <tuple>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/date_time_constants.h"
#include "origin/common/types/date_time_types.h"

#include "origin/date_time/date_time.h"

#include "detail/date_time_test_util.h"

namespace {
const std::vector<std::string_view> month_test_format = {"Y-%y-%m-%d-%H:%M %B",
                                                         "Y-%y-%m-%d-%H:%M %b",
                                                         "Y-%y-%m-%d-%H:%M %h",
                                                         "Y-%y-%m-%d-%H:%M %B %b %h"};

const std::vector<std::string_view> weekday_test_format = {
    "Y-%y-%m-%d-%H:%M %A", "Y-%y-%m-%d-%H:%M %a", "Y-%y-%m-%d-%H:%M %A %a"};
}  // namespace

namespace utils_test::date_time_test {

using TestStringParam = std::tuple<std::string_view, uint32_t, uint32_t>;

using namespace origin::date_time;

class DateTimeStFormatTimeStringTest : public ::testing::TestWithParam<TestStringParam> {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};
};

TEST_P(DateTimeStFormatTimeStringTest, FormatMatchesStdPutTime)
{
    auto format = std::get<0>(GetParam());
    auto month = std::get<1>(GetParam());
    auto wday = std::get<2>(GetParam());

    auto ts = get_now_timestamp_ms();
    DateTimeSt date_time{};
    ASSERT_EQ(local_date_time(ts, date_time), ERR_COMM_SUCCESS);
    auto time_info = timestamp_to_time_info(ts);
    date_time.month = month;
    date_time.wday = wday;
    time_info.tm_mon = static_cast<int32_t>(month - kDateTimeStartMonth);
    time_info.tm_wday = static_cast<int32_t>(wday);

    test_time_string(format, time_info, date_time);
}

INSTANTIATE_TEST_SUITE_P(LinuxAndAppleMonth,
                         DateTimeStFormatTimeStringTest,
                         testing::Combine(testing::ValuesIn(month_test_format),
                                          testing::Range(0U, 15U),
                                          testing::Values(2)));

INSTANTIATE_TEST_SUITE_P(LinuxAndAppleWeekday,
                         DateTimeStFormatTimeStringTest,
                         testing::Combine(testing::ValuesIn(weekday_test_format),
                                          testing::Values(10U),
                                          testing::Range(0U, 10U)));
}  // namespace utils_test::date_time_test
#endif
