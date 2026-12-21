/**
 * @file test_error_code_api.cpp
 * @brief test_error_code_api 测试。
 */
#include <gtest/gtest.h>

#include <origin/common/common_error_code.h>
#include <origin/date_time/date_time.h>
#include <origin/strings/strings.h>

#include <cstdarg>
#include <cstddef>
#include <string>

#include "origin/common/constants/date_time_constants.h"
#include "origin/common/macros/attributes.h"
#include "origin/common/macros/compiler.h"
#include "origin/common/macros/feature.h"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/type_traits.h"

namespace {

using namespace origin::date_time;

// 编译器族、线程局部存储和构建类型宏必须保持一致，避免公共头在不同编译器下分叉。
static_assert(COMPILER_MSVC + COMPILER_CLANG + COMPILER_GCC >= 1);
static_assert(!(COMPILER_MSVC && COMPILER_GCC));
static_assert(SUPPORTS_THREAD_LOCAL == 1, "C++11 thread_local should be available");
static_assert(ORIGIN_BUILD_DEBUG + ORIGIN_BUILD_RELEASE + ORIGIN_BUILD_RELWITHDEBINFO +
                      ORIGIN_BUILD_MINSIZEREL <=
                  1,
              "at most one build type macro may be set");

struct ATTR_ALIGNED(16) AlignedProbe {
    int values[4];
};
static_assert(alignof(AlignedProbe) == 16, "ATTR_ALIGNED must affect type alignment");

ErrorCode format_via_va_list_code(const char* format, std::string* out, ...)
{
    va_list args;
    va_start(args, out);
    const ErrorCode code = origin::strings::va_list_to_string(format, args, *out);
    va_end(args);
    return code;
}

TEST(CommonErrorCodeApiTest, MessagesAndMasking)
{
    EXPECT_STREQ(get_comm_err_msg(ERR_COMM_PARAM_OUT_OF_RANGE), "Input param out of range");
    EXPECT_STREQ(get_comm_err_msg(ERR_COMM_UNKNOWN_ERROR), "Unknown error");

    const ErrorCode code = MAKE_ERROR(ERR_SEV_ERROR, 0x10001u, 0x10002u, 0x10003u);
    EXPECT_EQ((code & ERR_MODULE_MASK) >> ERR_MODULE_SHIFT, 1u);
    EXPECT_EQ((code & ERR_TYPE_MASK) >> ERR_TYPE_SHIFT, 2u);
    EXPECT_EQ((code & ERR_ID_MASK) >> ERR_ID_SHIFT, 3u);
}

TEST(StringsErrorCodeApiTest, VaListFormatting)
{
    std::string out;
    EXPECT_EQ(format_via_va_list_code("value=%d", &out, 42), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "value=42");

    EXPECT_EQ(format_via_va_list_code("", &out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out.empty());

    EXPECT_EQ(format_via_va_list_code(nullptr, &out), ERR_COMM_PARAM_NULL);

    const std::string long_text(5000, 'x');
    EXPECT_EQ(format_via_va_list_code("%s", &out, long_text.c_str()), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, long_text);
}

static_assert(origin::type_traits::is_convertible_to_string_v<const std::string&>);
static_assert(origin::type_traits::is_convertible_to_string_v<int>);

TEST(DateTimeErrorCodeApiTest, GetNowDateTime)
{
    DateTimeSt now{};
    ASSERT_EQ(get_now_date_time(now), ERR_COMM_SUCCESS);
    EXPECT_GT(now.year, 1970u);

    const DateTimeSt value = get_now_date_time();
    EXPECT_GT(value.year, 1970u);
}

TEST(DateTimeErrorCodeApiTest, Conversions)
{
    DateTimeSt utc{};
    ASSERT_EQ(utc_date_time(0, utc), ERR_COMM_SUCCESS);
    EXPECT_EQ(utc.year, 1970u);
    EXPECT_EQ(utc.month, 1u);
    EXPECT_EQ(utc.day, 1u);

    DateTimeSt local{};
    ASSERT_EQ(local_date_time(0, local), ERR_COMM_SUCCESS);
    EXPECT_EQ(local.year, 1970u);

    DateTimeSt via_zone{};
    ASSERT_EQ(timestamp_to_date_time(0, TimeZone::Utc, via_zone), ERR_COMM_SUCCESS);
    EXPECT_EQ(via_zone.year, 1970u);

    // date_time_to_timestamp 按本地时区解释，用往返验证
    constexpr TimestampMs kKnownTimestamp = 1234567890000;
    DateTimeSt known{};
    ASSERT_EQ(local_date_time(kKnownTimestamp, known), ERR_COMM_SUCCESS);
    TimestampMs round_trip = 0;
    ASSERT_EQ(date_time_to_timestamp(known, round_trip), ERR_COMM_SUCCESS);
    EXPECT_EQ(round_trip, kKnownTimestamp);
}

TEST(DateTimeErrorCodeApiTest, NamesAndFormatting)
{
    EXPECT_TRUE(get_month_full_name(0).empty());
    EXPECT_EQ(get_month_full_name(1), "January");

    EXPECT_TRUE(get_weekday_full_name(9).empty());
    EXPECT_EQ(get_weekday_abbr_name(1), "Mon");

    DateTimeSt utc{};
    ASSERT_EQ(utc_date_time(0, utc), ERR_COMM_SUCCESS);

    std::string text;
    ASSERT_EQ(format_time_string(utc, "%Y-%m-%d", text), ERR_COMM_SUCCESS);
    EXPECT_EQ(text, "1970-01-01");

    std::string appended;
    ASSERT_EQ(append_time_string(appended, utc, "%Y"), ERR_COMM_SUCCESS);
    EXPECT_EQ(appended, "1970");

    char buffer[16] = {};
    size_t length = 0;
    ASSERT_EQ(format_time_buffer(buffer, sizeof(buffer), utc, "%Y", length), ERR_COMM_SUCCESS);
    EXPECT_EQ(length, 4u);
    EXPECT_STREQ(buffer, "1970");

    char tiny_buffer[2] = {};
    size_t small_length = 0;
    EXPECT_EQ(format_time_buffer(tiny_buffer, sizeof(tiny_buffer), utc, "%Y", small_length),
              ERR_COMM_BUFFER_OVERFLOW);
}

TEST(DateTimeErrorCodeApiTest, ValueReturningOverloads)
{
    constexpr TimestampMs kTimestamp = 0;  // 1970-01-01 00:00:00 UTC
    DateTimeSt utc{};
    ASSERT_EQ(utc_date_time(kTimestamp, utc), ERR_COMM_SUCCESS);

    // 值返回版：直接拿结果，不关心错误码
    EXPECT_EQ(format_time_string(utc), "1970-01-01 00:00:00");
    EXPECT_EQ(format_time_string(kTimestamp),
              format_time_string(kTimestamp, origin::date_time::kDefaultTimeFmt, TimeZone::Local));
    EXPECT_EQ(format_time_string(kTimestamp, "%Y", TimeZone::Utc), "1970");
    EXPECT_EQ(format_time_string(utc, "%Y/%m/%d"), "1970/01/01");

    char buffer[origin::date_time::kMaxTimeStrLen] = {};
    EXPECT_EQ(format_time_buffer(buffer, sizeof(buffer), utc),
              std::string("1970-01-01 00:00:00").size());
    EXPECT_STREQ(buffer, "1970-01-01 00:00:00");

    char utc_buffer[origin::date_time::kMaxTimeStrLen] = {};
    EXPECT_EQ(format_time_buffer(utc_buffer, sizeof(utc_buffer), kTimestamp, "%Y", TimeZone::Utc),
              4u);
    EXPECT_STREQ(utc_buffer, "1970");

    // 缓冲区不足时值返回版返回 0（错误码版会返回 ERR_COMM_BUFFER_OVERFLOW）
    char tiny_buffer[2] = {};
    EXPECT_EQ(format_time_buffer(tiny_buffer, sizeof(tiny_buffer), utc), 0u);
}

}  // namespace
