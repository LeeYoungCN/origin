/**
 * @file test_date_time_utils_string_timestamp.cpp
 * @brief test_date_time_utils_string_timestamp 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <string_view>
#include <tuple>
#include <vector>

#include "origin/common/constants/date_time_constants.h"
#include "origin/common/types/date_time_types.h"

#include "origin/date_time/date_time.h"

#include "test_date_time_common.h"

namespace utils_test::date_time_test {

using TestBufferParam = std::tuple<std::string_view, int32_t>;

using namespace origin::date_time;

const std::vector<std::string_view> test_millis_formats = {
    "%Y-%y-%m-%d-%H:%M:%S-%A-%a-%B-%b-%h-%3f",
    "%3f",
    "%Y-%y-%m-%d-%H:%M:%S-%A-%a-%B-%3f-%b-%h",
    "%3f%3f%3f%3f",
    "%3f3f3f3f%3f"};

class TestDateTimeUtilsTimestampBuffer : public ::testing::TestWithParam<TestBufferParam> {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};
};

TEST_P(TestDateTimeUtilsTimestampBuffer, TimestampMs)
{
    const auto& format = std::get<0>(GetParam());
    auto day = std::get<1>(GetParam());
    TimestampMs const curr_ts = get_now_timestamp_ms() + day * kMillisPerDay;

    test_time_buffer(format, kMaxTimeStrLen, curr_ts);
}

INSTANTIATE_TEST_SUITE_P(Day,
                         TestDateTimeUtilsTimestampBuffer,
                         testing::Combine(testing::Values("%Y-%y-%m-%d %H:%M:%S %A %a %B %b"),
                                          testing::Range(0, 365, 10)));

#ifdef __linux__
INSTANTIATE_TEST_SUITE_P(Linux,
                         TestDateTimeUtilsTimestampBuffer,
                         testing::Combine(testing::ValuesIn(test_millis_formats),
                                          testing::Values(0)));
#endif

class TestDateTimeUtilsTimestampStr : public ::testing::TestWithParam<std::string_view> {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};
};

TEST_P(TestDateTimeUtilsTimestampStr, TimestampMs)
{
    const auto& format = GetParam();
    TimestampMs const curr_ts = get_now_timestamp_ms();
    test_time_string(format, curr_ts);
}

INSTANTIATE_TEST_SUITE_P(Format,
                         TestDateTimeUtilsTimestampStr,
                         testing::Values(kDefaultTimeFmt,
                                         "%Y-%m-%d %H:%M:%S %B",
                                         "%Y-%m-%d %H:%M:%S %b",
                                         "%Y-%m-%d %H:%M:%S %A",
                                         "%Y-%m-%d%H:%M:%S %a",
                                         "%Y%y%m%d%H%M%S%A%a%B%b",
                                         "%y-%m-%d%H:%M:%S",
                                         "%Y-%m-%d %H:%M:%S",
                                         "%Y%m%d%H%M%S",
                                         "%Y%m%d%H%M%S%%",
                                         "%%%%Y",
                                         "asdffsfsaf...."));

#ifdef _MSVC
INSTANTIATE_TEST_SUITE_P(Windows, TestFormatTimeString, testing::ValuesIn(test_millis_formats));
#endif
}  // namespace utils_test::date_time_test
