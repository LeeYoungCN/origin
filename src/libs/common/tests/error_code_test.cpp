/**
 * @file error_code_test.cpp
 * @brief 公共错误目录与统一查询测试。
 */
#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <string>

#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"

namespace common_test {
namespace {

// 模块错误码：按模块号段分组列出，段内数值由 error_codes.h 决定。
constexpr ErrorCode kModuleCodes[] = {
    ERR_COMM_SUCCESS,
    ERR_COMM_MALLOC_FAILED,
    ERR_COMM_IDX_OUT_OF_RANGE,
    ERR_COMM_ENUM_INVALID,
    ERR_COMM_PARAM_NULL,
    ERR_COMM_PARAM_INVALID,
    ERR_COMM_PARAM_OUT_OF_RANGE,
    ERR_COMM_PARAM_EMPTY,
    ERR_COMM_BUFFER_OVERFLOW,
    ERR_DATE_TIME_MONTH_INVALID,
    ERR_DATE_TIME_WEEKDAY_INVALID,
    ERR_DATE_TIME_TIMEZONE_INVALID,
    ERR_DATE_TIME_TIMESTAMP_INVALID,
    ERR_FILESYS_NOT_FOUND,
    ERR_FILESYS_PERMISSION_DENIED,
    ERR_FILESYS_PATH_TOO_LONG,
    ERR_FILESYS_ALREADY_EXISTS,
    ERR_FILESYS_NOT_DIRECTORY,
    ERR_FILESYS_NOT_FILE,
    ERR_FILESYS_IO_ERROR,
    ERR_FILESYS_DIR_NOT_EMPTY,
    ERR_FILESYS_PATH_INVALID,
    ERR_FILESYS_SHARING_VIOLATION,
    ERR_FILESYS_IS_A_DIRECTORY,
    ERR_FILESYS_FILE_NOT_OPEN,
    ERR_FILESYS_PATH_UTF8_INVALID,
    ERR_FILESYS_PATH_ENCODE_FAILED,
    ERR_CONTAINER_OVERFLOW,
};

// 模块号段表：每模块预留 100 个编号，段首保留不用（COMM 段首为成功码 0）。
// 修改 error_codes.h 的号段时需同步本表与文档。
struct ErrorCodeRange {
    ErrorCode begin;
    ErrorCode end;
    const char* name;
};

constexpr ErrorCodeRange kModuleRanges[] = {
    {0, 99, "COMM"},
    {100, 199, "DATE_TIME"},
    {200, 299, "FILESYS"},
    {300, 399, "CONTAINER"},
};

// 兜底错误码：固定占用 10000 起的预留段，位于全表末尾。
constexpr ErrorCode kFallbackCodes[] = {
    ERR_COMM_SYSTEM_ERROR,
    ERR_COMM_GENERIC_ERROR,
    ERR_COMM_UNKNOWN_ERROR,
};

constexpr ErrorCode kFallbackCodeBase = 10000;

template <std::size_t N>
void expect_catalog_registered(const ErrorCode (&codes)[N])
{
    for (const ErrorCode code : codes) {
        EXPECT_STRNE(get_error_code_name(code), "ERR_UNKNOWN_CODE");
        EXPECT_STRNE(get_error_message(code), "Unknown error code");
    }
}

template <std::size_t N>
void expect_messages_format_safe(const ErrorCode (&codes)[N])
{
    for (const ErrorCode code : codes) {
        const std::string message = get_error_message(code);
        for (const char ch : message) {
            const auto byte = static_cast<unsigned char>(ch);
            EXPECT_NE(ch, '"') << "code=" << code;
            EXPECT_NE(ch, '\\') << "code=" << code;
            EXPECT_FALSE(byte < 0x20 || byte == 0x7F) << "code=" << code;
        }
    }
}

}  // namespace

TEST(ErrorCodeTest, SuccessIsZero)
{
    EXPECT_EQ(ERR_COMM_SUCCESS, 0u);
    EXPECT_STREQ(get_error_code_name(ERR_COMM_SUCCESS), "ERR_COMM_SUCCESS");
    EXPECT_STREQ(get_error_message(ERR_COMM_SUCCESS), "Success");
}

TEST(ErrorCodeTest, ModuleCodesStayWithinReservedRanges)
{
    for (const ErrorCode code : kModuleCodes) {
        bool in_range = false;
        for (const ErrorCodeRange& range : kModuleRanges) {
            in_range = in_range || (code >= range.begin && code <= range.end);
        }
        EXPECT_TRUE(in_range) << "code=" << code;
    }
}

TEST(ErrorCodeTest, ModuleCodesAreSequentialWithinRanges)
{
    for (const ErrorCodeRange& range : kModuleRanges) {
        // COMM 段从成功码 0 开始连续；其余段段首保留，错误码从 begin + 1 开始连续。
        ErrorCode expected = range.begin == 0 ? 0 : range.begin + 1;
        for (const ErrorCode code : kModuleCodes) {
            if (code < range.begin || code > range.end) {
                continue;
            }
            EXPECT_EQ(code, expected) << range.name;
            ++expected;
        }
    }
}

TEST(ErrorCodeTest, ModuleRangesDoNotOverlap)
{
    for (std::size_t i = 0; i < std::size(kModuleRanges); ++i) {
        EXPECT_LE(kModuleRanges[i].begin, kModuleRanges[i].end) << kModuleRanges[i].name;
        if (i > 0) {
            EXPECT_LT(kModuleRanges[i - 1].end, kModuleRanges[i].begin) << kModuleRanges[i].name;
        }
    }
}

TEST(ErrorCodeTest, FallbackCodesUseReservedBlock)
{
    for (std::size_t i = 0; i < std::size(kFallbackCodes); ++i) {
        EXPECT_EQ(kFallbackCodes[i], kFallbackCodeBase + i);
        EXPECT_GT(kFallbackCodes[i], kModuleRanges[std::size(kModuleRanges) - 1].end);
    }
}

TEST(ErrorCodeTest, CatalogCoversAllCodes)
{
    expect_catalog_registered(kModuleCodes);
    expect_catalog_registered(kFallbackCodes);
}

TEST(ErrorCodeTest, CatalogMessagesAreFormatSafe)
{
    expect_messages_format_safe(kModuleCodes);
    expect_messages_format_safe(kFallbackCodes);
}

TEST(ErrorCodeTest, RepresentativeMessagesAndNames)
{
    EXPECT_STREQ(get_error_message(ERR_COMM_PARAM_NULL), "Input param NULL");
    EXPECT_STREQ(get_error_message(ERR_DATE_TIME_MONTH_INVALID), "Month invalid");
    EXPECT_STREQ(get_error_message(ERR_FILESYS_NOT_FOUND), "Target not found");
    EXPECT_STREQ(get_error_message(ERR_CONTAINER_OVERFLOW), "Container overflow");
    EXPECT_STREQ(get_error_code_name(ERR_FILESYS_NOT_FOUND), "ERR_FILESYS_NOT_FOUND");
}

TEST(ErrorCodeTest, UnknownCodesReturnDefaults)
{
    constexpr ErrorCode kUnknown = 999;
    EXPECT_STREQ(get_error_code_name(kUnknown), "ERR_UNKNOWN_CODE");
    EXPECT_STREQ(get_error_message(kUnknown), "Unknown error code");
}

TEST(ErrorCodeTest, FormatErrorCodeUsesFixedLayout)
{
    EXPECT_EQ(origin::format_error_code(ERR_FILESYS_NOT_FOUND),
              "code=\"ERR_FILESYS_NOT_FOUND\", message=\"Target not found\"");
    EXPECT_EQ(origin::format_error_code(ERR_COMM_SUCCESS),
              "code=\"ERR_COMM_SUCCESS\", message=\"Success\"");
    EXPECT_EQ(origin::format_error_code(999),
              "code=\"UNKNOWN(0x00000000000003E7)\", message=\"Unknown error code\"");
}

TEST(ErrorCodeTest, FormatErrorCodeNameOmitsMessage)
{
    EXPECT_EQ(origin::format_error_code_name(ERR_FILESYS_NOT_FOUND),
              "code=\"ERR_FILESYS_NOT_FOUND\"");
    EXPECT_EQ(origin::format_error_code_name(ERR_COMM_SUCCESS), "code=\"ERR_COMM_SUCCESS\"");
    EXPECT_EQ(origin::format_error_code_name(999), "code=\"UNKNOWN(0x00000000000003E7)\"");
}

}  // namespace common_test
