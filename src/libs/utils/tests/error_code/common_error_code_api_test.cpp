/**
 * @file common_error_code_api_test.cpp
 * @brief 公共错误码接口与平台宏契约测试。
 */
#include <gtest/gtest.h>

#include <origin/common/common_error_code.h>

#include <string>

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

static_assert(origin::type_traits::is_convertible_to_string_v<const std::string&>);
static_assert(origin::type_traits::is_convertible_to_string_v<int>);

TEST(CommonErrorCodeApiTest, MessagesAndMasking)
{
    EXPECT_STREQ(get_comm_err_msg(ERR_COMM_PARAM_OUT_OF_RANGE), "Input param out of range");
    EXPECT_STREQ(get_comm_err_msg(ERR_COMM_UNKNOWN_ERROR), "Unknown error");

    const ErrorCode code = MAKE_ERROR(ERR_SEV_ERROR, 0x10001u, 0x10002u, 0x10003u);
    EXPECT_EQ((code & ERR_MODULE_MASK) >> ERR_MODULE_SHIFT, 1u);
    EXPECT_EQ((code & ERR_TYPE_MASK) >> ERR_TYPE_SHIFT, 2u);
    EXPECT_EQ((code & ERR_ID_MASK) >> ERR_ID_SHIFT, 3u);
}

}  // namespace
