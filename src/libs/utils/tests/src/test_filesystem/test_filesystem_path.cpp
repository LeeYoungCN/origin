/**
 * @file test_filesystem_path.cpp
 * @brief 路径词法操作测试：is_absolute_path、normalize_path、join_paths。
 */
#include "gtest/gtest.h"

#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/macros/compiler.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class TestFilesystemPath : public TestFilesystemBase {};

TEST_F(TestFilesystemPath, IsAbsolutePathFixturePaths)
{
    EXPECT_TRUE(is_absolute_path(process_));
    EXPECT_TRUE(is_absolute_path(cwd_));
    EXPECT_TRUE(is_absolute_path(process_parent_));
}

TEST_F(TestFilesystemPath, IsAbsolutePathEmptyAndRelative)
{
    bool out = true;
    EXPECT_EQ(is_absolute_path("", out), ERR_COMM_SUCCESS);
    EXPECT_FALSE(out);

    out = true;
    EXPECT_EQ(is_absolute_path("a/b", out), ERR_COMM_SUCCESS);
    EXPECT_FALSE(out);

    EXPECT_FALSE(is_absolute_path(""));
    EXPECT_FALSE(is_absolute_path("a/b"));
}

TEST_F(TestFilesystemPath, IsAbsolutePathInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    bool out = true;
    EXPECT_EQ(is_absolute_path(invalid, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_TRUE(out);
    EXPECT_FALSE(is_absolute_path(invalid));
}

#if OS_WINDOWS
TEST_F(TestFilesystemPath, IsAbsolutePathWindows)
{
    bool out = false;
    EXPECT_EQ(is_absolute_path(R"(\\server\share\dir)", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
    EXPECT_TRUE(is_absolute_path("//server/share/dir"));
    EXPECT_TRUE(is_absolute_path(R"(\\?\C:\dir)"));
    EXPECT_TRUE(is_absolute_path(R"(\\.\COM1)"));
    // 双分隔符前缀一律视为绝对，不校验 UNC 完整性。
    EXPECT_TRUE(is_absolute_path("///"));
    EXPECT_TRUE(is_absolute_path("//"));
    EXPECT_TRUE(is_absolute_path(R"(\\server)"));
    const std::string extended_prefix = R"(\\?\)";
    EXPECT_TRUE(is_absolute_path(extended_prefix));
}
#endif

TEST_F(TestFilesystemPath, NormalizePathAbsolute)
{
    const std::string base_name = get_filename(process_);
    const std::string test_path = process_parent_ + PATH_SEP + "." + PATH_SEP + base_name;
    const std::string result = normalize_path(test_path);
    EXPECT_EQ(process_, result);
    EXPECT_TRUE(is_absolute_path(result));
}

TEST_F(TestFilesystemPath, NormalizePathWithDots)
{
    const std::string test = "a/b/../c/./d";
    std::string expect(MAX_PATH_STD, '\0');
    const auto len = snprintf(expect.data(), MAX_PATH_STD, "a%sc%sd", PATH_SEP, PATH_SEP);
    expect.resize(static_cast<size_t>(len));
    EXPECT_EQ(normalize_path(test), expect);
}

TEST_F(TestFilesystemPath, NormalizePathEmpty)
{
    EXPECT_EQ(normalize_path(""), "");
}

TEST_F(TestFilesystemPath, JoinPathsEmptyList)
{
    EXPECT_EQ(join_paths({}), "");
}

TEST_F(TestFilesystemPath, JoinPathsSegments)
{
    const std::vector<std::string> parts = {"a", "b", "c"};
    std::string expect(MAX_PATH_STD, '\0');
    const auto len = snprintf(expect.data(), MAX_PATH_STD, "a%sb%sc", PATH_SEP, PATH_SEP);
    expect.resize(static_cast<size_t>(len));
    EXPECT_EQ(join_paths(parts), expect);
}

}  // namespace utils_test::filesystem_test
