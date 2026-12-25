/**
 * @file path_test.cpp
 * @brief 路径词法操作测试：is_absolute_path、normalize_path、join_paths。
 */
#include "gtest/gtest.h"

#include <cstddef>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/error/error_codes.h"
#include "origin/common/macros/compiler.h"

#include "origin/filesystem/filesystem.h"

#include "detail/filesystem_test_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class FilesystemPathTest : public FilesystemTestBase {};

TEST_F(FilesystemPathTest, IsAbsolutePathFixturePaths)
{
    bool out = false;
    EXPECT_EQ(is_absolute_path(process_, out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);

    out = false;
    EXPECT_EQ(is_absolute_path(cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);

    out = false;
    EXPECT_EQ(is_absolute_path(process_parent_, out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
}

TEST_F(FilesystemPathTest, IsAbsolutePathEmptyAndRelative)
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

TEST_F(FilesystemPathTest, IsAbsolutePathInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    bool out = true;
    EXPECT_EQ(is_absolute_path(invalid, out), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_TRUE(out);
    EXPECT_FALSE(is_absolute_path(invalid));
}

#if OS_WINDOWS
TEST_F(FilesystemPathTest, IsAbsolutePathWindows)
{
    bool out = false;
    EXPECT_EQ(is_absolute_path(R"(\\server\share\dir)", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
    EXPECT_EQ(is_absolute_path("//server/share/dir", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
    EXPECT_EQ(is_absolute_path(R"(\\?\C:\dir)", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
    EXPECT_EQ(is_absolute_path(R"(\\.\COM1)", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
    // 双分隔符前缀一律视为绝对，不校验 UNC 完整性。
    EXPECT_EQ(is_absolute_path("///", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
    EXPECT_EQ(is_absolute_path("//", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
    EXPECT_EQ(is_absolute_path(R"(\\server)", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
    const std::string extended_prefix = R"(\\?\)";
    EXPECT_EQ(is_absolute_path(extended_prefix, out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);
}

TEST_F(FilesystemPathTest, NormalizePathUnc)
{
    std::string out = "dirty";
    EXPECT_EQ(normalize_path(R"(\\server\share\dir\.\sub\..)", out), ERR_COMM_SUCCESS);
    // 以 .. 结尾时 lexically_normal 保留尾分隔符。
    EXPECT_EQ(out, R"(\\server\share\dir\)");

    EXPECT_EQ(normalize_path(R"(\\server\share\dir)", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(\\server\share\dir)");

    EXPECT_EQ(normalize_path("//server/share/dir", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(\\server\share\dir)");
}

TEST_F(FilesystemPathTest, JoinPathsUnc)
{
    std::string out = "dirty";
    EXPECT_EQ(join_paths({R"(\\server\share)", "dir"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(\\server\share\dir)");

    EXPECT_EQ(join_paths({R"(\\server\share\base)", "sub", "file.txt"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(\\server\share\base\sub\file.txt)");

    EXPECT_EQ(join_paths({"a", R"(\\server\share\dir)"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(\\server\share\dir)");

    EXPECT_EQ(join_paths({"a", R"(\\server\share)", "dir"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(\\server\share\dir)");

    EXPECT_EQ(join_paths({"a", "b", R"(\\server\share)", "sub", "file.txt"}, out),
              ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(\\server\share\sub\file.txt)");
}
#endif

TEST_F(FilesystemPathTest, NormalizePathAbsolute)
{
    const std::string base_name = get_filename(process_);
    const std::string test_path = process_parent_ + kPathSep + "." + kPathSep + base_name;
    std::string out;
    EXPECT_EQ(normalize_path(test_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, process_);
    EXPECT_TRUE(is_absolute_path(out));
}

TEST_F(FilesystemPathTest, NormalizePathWithDots)
{
    const std::string test = "a/b/../c/./d";
    std::string expect(kMaxPathStd, '\0');
    const auto len = snprintf(expect.data(), kMaxPathStd, "a%sc%sd", kPathSep, kPathSep);
    expect.resize(static_cast<size_t>(len));
    std::string out = "dirty";
    EXPECT_EQ(normalize_path(test, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(FilesystemPathTest, NormalizePathEmpty)
{
    std::string out = "dirty";
    EXPECT_EQ(normalize_path("", out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out.empty());

    EXPECT_EQ(normalize_path(""), "");
}

TEST_F(FilesystemPathTest, NormalizePathInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string out = "sentinel";
    EXPECT_EQ(normalize_path(invalid, out), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, "sentinel");
    EXPECT_EQ(normalize_path(invalid), "");
}

TEST_F(FilesystemPathTest, JoinPathsEmptyList)
{
    std::string out = "dirty";
    EXPECT_EQ(join_paths({}, out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out.empty());

    EXPECT_EQ(join_paths({}), "");
}

TEST_F(FilesystemPathTest, JoinPathsSegments)
{
    const std::vector<std::string> parts = {"a", "b", "c"};
    std::string expect(kMaxPathStd, '\0');
    const auto len = snprintf(expect.data(), kMaxPathStd, "a%sb%sc", kPathSep, kPathSep);
    expect.resize(static_cast<size_t>(len));

    std::string out = "dirty";
    EXPECT_EQ(join_paths(parts, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);

    EXPECT_EQ(join_paths(parts), expect);
}

TEST_F(FilesystemPathTest, JoinPathsAbsoluteSegmentReplacesPrevious)
{
#if OS_WINDOWS
    std::string out = "dirty";
    EXPECT_EQ(join_paths({"a", R"(C:\x)"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(C:\x)");

    out = "dirty";
    EXPECT_EQ(join_paths({R"(C:\base)", R"(D:\other)"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(D:\other)");

    out = "dirty";
    EXPECT_EQ(join_paths({R"(C:\base)", R"(\foo)"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, R"(C:\foo)");

    out = "dirty";
    EXPECT_EQ(join_paths({"a", "C:foo"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "C:foo");
#else
    std::string out = "dirty";
    EXPECT_EQ(join_paths({"a", "/abs"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "/abs");

    out = "dirty";
    EXPECT_EQ(join_paths({"a", "b", "/c/d"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "/c/d");
#endif
}

TEST_F(FilesystemPathTest, JoinPathsEmptySegments)
{
    std::string expect(kMaxPathStd, '\0');
    const auto len = snprintf(expect.data(), kMaxPathStd, "a%sb", kPathSep);
    expect.resize(static_cast<size_t>(len));

    std::string out = "dirty";
    EXPECT_EQ(join_paths({"a", "", "b"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);

    out = "dirty";
    EXPECT_EQ(join_paths({"", "a", "", "b", ""}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);

    EXPECT_EQ(join_paths({"", "", ""}, out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out.empty());

    EXPECT_EQ(join_paths({"a", "", "b"}), expect);
}

TEST_F(FilesystemPathTest, JoinPathsInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string out = "sentinel";
    EXPECT_EQ(join_paths({"a", invalid}, out), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, "sentinel");
    EXPECT_EQ(join_paths({invalid}), "");
}

TEST_F(FilesystemPathTest, JoinPathsInitializerListAcceptsStringView)
{
    std::string expect(kMaxPathStd, '\0');
    const auto len = snprintf(expect.data(), kMaxPathStd, "a%sb%sc", kPathSep, kPathSep);
    expect.resize(static_cast<size_t>(len));

    const std::string dir = "a";
    const std::string_view sub = "b";
    std::string out = "dirty";
    EXPECT_EQ(join_paths({dir, sub, "c"}, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);

    EXPECT_EQ(join_paths({dir, sub, "c"}), expect);
    EXPECT_EQ(join_paths({dir, std::string_view(""), "c"}), join_paths({dir, "c"}));
}

TEST_F(FilesystemPathTest, IsPathTooLongUsesPlatformNativeUnits)
{
#if OS_WINDOWS
    // 20000 个三字节 UTF-8 字符 = 60000 字节，但只有 20000 个 UTF-16 码元。
    std::string utf8_path;
    utf8_path.reserve(60000);
    for (int i = 0; i < 20000; ++i) {
        utf8_path += "\xE4\xB8\xAD";
    }
    EXPECT_FALSE(is_path_too_long(utf8_path));
    EXPECT_TRUE(is_path_too_long(std::string(kMaxPathLong + 1, 'a')));
#else
    EXPECT_FALSE(is_path_too_long("short"));
    EXPECT_TRUE(is_path_too_long(std::string(kMaxPathStd + 1, 'a')));
#endif
}

TEST_F(FilesystemPathTest, IsPathTooLongInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
#if OS_WINDOWS
    // 无法转成 UTF-16 的路径不可能被 Windows API 使用，按“过长”处理。
    EXPECT_TRUE(is_path_too_long(invalid));
#else
    // POSIX 只比较 UTF-8 字节数，不校验内容。
    EXPECT_FALSE(is_path_too_long(invalid));
#endif
}

}  // namespace utils_test::filesystem_test
