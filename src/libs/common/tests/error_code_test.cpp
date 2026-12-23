/**
 * @file error_code_test.cpp
 * @brief 公共错误目录与统一文案查询测试。
 */
#include <gtest/gtest.h>

#include <cstddef>

#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"

namespace common_test {
namespace {

constexpr ErrorCode kCommonCodes[] = {
    ERR_COMM_MALLOC_FAILED,
    ERR_COMM_IDX_OUT_OF_RANGE,
    ERR_COMM_ENUM_INVALID,
    ERR_COMM_PARAM_NULL,
    ERR_COMM_PARAM_INVALID,
    ERR_COMM_PARAM_OUT_OF_RANGE,
    ERR_COMM_PARAM_EMPTY,
    ERR_COMM_BUFFER_OVERFLOW,
    ERR_COMM_SYSTEM_ERROR,
    ERR_COMM_GENERIC_ERROR,
    ERR_COMM_UNKNOWN_ERROR,
};

constexpr ErrorCode kDateTimeCodes[] = {
    ERR_DATE_TIME_MONTH_INVALID,
    ERR_DATE_TIME_WEEKDAY_INVALID,
    ERR_DATE_TIME_TIMEZONE_INVALID,
    ERR_DATE_TIME_TIMESTAMP_INVALID,
};

constexpr ErrorCode kFilesysCodes[] = {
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
};

constexpr ErrorCode kContainerCodes[] = {ERR_CONTAINER_OVERFLOW};

template <std::size_t N>
void expect_catalog(const ErrorCode (&codes)[N], ErrCategory expected_category)
{
    for (const ErrorCode code : codes) {
        EXPECT_NE(code, ERR_COMM_SUCCESS);
        EXPECT_EQ(code & ERR_RESERVED_MASK, 0u);
        EXPECT_EQ((code & ERR_CATEGORY_MASK) >> ERR_CATEGORY_SHIFT, expected_category);
        EXPECT_STRNE(get_error_message(code), "Unknown error code");
    }
}

}  // namespace

TEST(ErrorCodeTest, SuccessIsZero)
{
    EXPECT_EQ(ERR_COMM_SUCCESS, 0u);
    EXPECT_STREQ(get_error_message(ERR_COMM_SUCCESS), "success");
}

TEST(ErrorCodeTest, CatalogCoversAllCategories)
{
    expect_catalog(kCommonCodes, COMMON_CATEGORY_ID);
    expect_catalog(kDateTimeCodes, DATE_TIME_CATEGORY_ID);
    expect_catalog(kFilesysCodes, FILESYS_CATEGORY_ID);
    expect_catalog(kContainerCodes, CONTAINER_CATEGORY_ID);
}

TEST(ErrorCodeTest, CrossCategoryMessagesAreResolvedUniformly)
{
    EXPECT_STREQ(get_error_message(ERR_COMM_PARAM_NULL), "Input param NULL");
    EXPECT_STREQ(get_error_message(ERR_DATE_TIME_MONTH_INVALID), "Month invalid");
    EXPECT_STREQ(get_error_message(ERR_FILESYS_NOT_FOUND), "Target not found");
    EXPECT_STREQ(get_error_message(ERR_CONTAINER_OVERFLOW), "Container overflow");
}

TEST(ErrorCodeTest, UnknownCodesReturnDefaultMessage)
{
    EXPECT_STREQ(get_error_message(MAKE_ERROR(COMMON_CATEGORY_ID, 999u)), "Unknown error code");
    EXPECT_STREQ(get_error_message(MAKE_ERROR(DATE_TIME_CATEGORY_ID, 0u)), "Unknown error code");
    EXPECT_STREQ(get_error_message(MAKE_ERROR(99u, 1u)), "Unknown error code");
    EXPECT_STREQ(get_error_message(ERR_COMM_PARAM_INVALID | ERR_RESERVED_MASK),
                 "Unknown error code");
}

}  // namespace common_test
