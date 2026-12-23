/**
 * @file strings_error_code_api_test.cpp
 * @brief strings 模块错误码接口测试。
 */
#include <gtest/gtest.h>

#include <origin/common/types/error_code_types.h>
#include <origin/strings/strings.h>

#include <cstdarg>
#include <string>

#include "origin/common/error/error_codes.h"

namespace {

ErrorCode format_via_va_list_code(const char* format, std::string* out, ...)
{
    va_list args;
    va_start(args, out);
    const ErrorCode code = origin::strings::va_list_to_string(format, args, *out);
    va_end(args);
    return code;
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

}  // namespace
