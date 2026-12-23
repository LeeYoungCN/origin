/**
 * @file common_error_code_api_test.cpp
 * @brief 公共错误码接口与平台宏契约测试。
 */
#include <gtest/gtest.h>

#include <string>

#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/macros/attributes.h"
#include "origin/common/macros/compiler.h"
#include "origin/common/macros/feature.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/type_traits.h"

namespace {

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

static_assert(origin::type_traits::kIsConvertibleToStringV<const std::string&>);
static_assert(origin::type_traits::kIsConvertibleToStringV<int>);

TEST(CommonErrorCodeApiTest, MessagesAndMasking)
{
    // utils 接口也可能返回 Common 错误码：统一入口按 category 解析。
    EXPECT_STREQ(get_error_message(ERR_COMM_PARAM_NULL), "Input param NULL");
    EXPECT_STREQ(get_error_message(ERR_COMM_PARAM_OUT_OF_RANGE), "Input param out of range");
    EXPECT_STREQ(get_error_message(ERR_COMM_UNKNOWN_ERROR), "Unknown error");
    EXPECT_STREQ(get_error_message(ERR_FILESYS_NOT_FOUND), "Target not found");

    const ErrorCode code = MAKE_ERROR(0x10001u, 0x20003u);
    EXPECT_EQ(code & ERR_RESERVED_MASK, 0u);
    EXPECT_EQ((code & ERR_CATEGORY_MASK) >> ERR_CATEGORY_SHIFT, 1u);
    EXPECT_EQ((code & ERR_ID_MASK) >> ERR_ID_SHIFT, 3u);
}

TEST(CommonErrorCodeApiTest, SuccessIsZeroAndAllErrorsAreNonZero)
{
    EXPECT_EQ(ERR_COMM_SUCCESS, 0u);

    const ErrorCode codes[] = {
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
    for (const ErrorCode value : codes) {
        EXPECT_NE(value, ERR_COMM_SUCCESS);
        EXPECT_EQ(value & ERR_RESERVED_MASK, 0u);
        EXPECT_EQ((value & ERR_CATEGORY_MASK) >> ERR_CATEGORY_SHIFT, COMMON_CATEGORY_ID);
    }
}

}  // namespace
