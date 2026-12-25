/**
 * @file kv_test.cpp
 * @brief KV 字段格式化测试。
 */
#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <string_view>

#include "origin/common/format/kv.hpp"

namespace common_test {

TEST(KvTest, StringValueIsQuoted)
{
    EXPECT_EQ(origin::format_kv_field("path", "C:\\a"), R"(path="C:\a")");
    EXPECT_EQ(origin::format_kv_field("code", std::string("ERR_COMM_PARAM_NULL")),
              R"(code="ERR_COMM_PARAM_NULL")");
    EXPECT_EQ(origin::format_kv_field("name", std::string_view("abc")), R"(name="abc")");
}

TEST(KvTest, ArithmeticValueIsBare)
{
    EXPECT_EQ(origin::format_kv_field("path_size", std::size_t{3}), "path_size=3");
    EXPECT_EQ(origin::format_kv_field("count", 12), "count=12");
    EXPECT_EQ(origin::format_kv_field("recursive", false), "recursive=false");
    EXPECT_EQ(origin::format_kv_field("overwrite", true), "overwrite=true");
}

TEST(KvTest, EmptyStringValueIsQuoted)
{
    EXPECT_EQ(origin::format_kv_field("directory", ""), R"(directory="")");
}

}  // namespace common_test
