/**
 * @file test_date_time_utils_string_date_time.cpp
 * @brief test_date_time_utils_string_date_time 测试。
 */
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

#include "test_date_time_common.h"

namespace {
const std::vector<std::string_view> month_test_format = {"Y-%y-%m-%d-%H:%M %B",
                                                         "Y-%y-%m-%d-%H:%M %b",
                                                         "Y-%y-%m-%d-%H:%M %h",
                                                         "Y-%y-%m-%d-%H:%M %B %b %h"};

const std::vector<std::string_view> weekday_test_format = {
    "Y-%y-%m-%d-%H:%M %A", "Y-%y-%m-%d-%H:%M %a", "Y-%y-%m-%d-%H:%M %A %a"};
}  // namespace

namespace utils_test::date_time_test {

using TestBufferParam = std::tuple<std::string_view, uint32_t, uint32_t, uint32_t>;
using TestStringParam = std::tuple<std::string_view, uint32_t, uint32_t>;

using namespace origin::date_time;

class DateTimeUtilsFmtTimeCompBufferTest : public ::testing::TestWithParam<TestBufferParam> {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};
};

TEST_P(DateTimeUtilsFmtTimeCompBufferTest, DateTimeSt)
{
    auto format = std::get<0>(GetParam());
    auto length = std::get<1>(GetParam());
    auto month = std::get<2>(GetParam());
    auto wday = std::get<3>(GetParam());

    auto ts = get_now_timestamp_ms();
    DateTimeSt date_time{};
    ASSERT_EQ(local_date_time(ts, date_time), ERR_COMM_SUCCESS);
    auto time_info = timestamp_to_time_info(ts);
    date_time.month = month;
    date_time.wday = wday;
    time_info.tm_mon = static_cast<int32_t>(month - kDateTimeStartMonth);
    time_info.tm_wday = static_cast<int32_t>(wday);

    test_time_buffer(format, length, time_info, date_time);
}

INSTANTIATE_TEST_SUITE_P(Length,
                         DateTimeUtilsFmtTimeCompBufferTest,
                         testing::Combine(testing::Values("%Y-%y-%m-%d-%H:%M:%S-%A-%a-%B-%b-%h",
                                                          "111"),
                                          testing::Range(1U, 50U, 5U),
                                          testing::Values(2),
                                          testing::Values(2)));

#if defined(__linux__) || defined(__APPLE__)
INSTANTIATE_TEST_SUITE_P(LinuxAndAppleMonth,
                         DateTimeUtilsFmtTimeCompBufferTest,
                         testing::Combine(testing::ValuesIn(month_test_format),
                                          testing::Values(kMaxTimeStrLen),
                                          testing::Range(0U, 15U),
                                          testing::Values(2)));

INSTANTIATE_TEST_SUITE_P(LinuxAndAppleWeekday,
                         DateTimeUtilsFmtTimeCompBufferTest,
                         testing::Combine(testing::ValuesIn(weekday_test_format),
                                          testing::Values(kMaxTimeStrLen),
                                          testing::Values(10U),
                                          testing::Range(0U, 10U)));
#endif

#if defined(__linux__) || defined(__APPLE__)
class DateTimeUtilsTimeCompStrTest : public ::testing::TestWithParam<TestStringParam> {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};
};

TEST_P(DateTimeUtilsTimeCompStrTest, DateTimeSt)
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
                         DateTimeUtilsTimeCompStrTest,
                         testing::Combine(testing::ValuesIn(month_test_format),
                                          testing::Range(0U, 15U),
                                          testing::Values(2)));

INSTANTIATE_TEST_SUITE_P(LinuxAndAppleWeekday,
                         DateTimeUtilsTimeCompStrTest,
                         testing::Combine(testing::ValuesIn(weekday_test_format),
                                          testing::Values(10U),
                                          testing::Range(0U, 10U)));
#endif
}  // namespace utils_test::date_time_test
