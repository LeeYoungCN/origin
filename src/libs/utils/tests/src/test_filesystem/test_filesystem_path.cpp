/**
 * @file filesystem_test.cpp
 * @brief 文件系统路径操作测试。
 */
#include "gtest/gtest.h"

#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/macros/compiler.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class TestFilesystemPath : public TestFilesystemBase {};

TEST_F(TestFilesystemPath, ProcessPath)
{
    EXPECT_FALSE(process_.empty());
    EXPECT_EQ(get_entry_type(process_), EntryType::FILE);
}

TEST_F(TestFilesystemPath, ProcessDir)
{
    EXPECT_FALSE(process_parent_.empty());
    EXPECT_EQ(get_entry_type(process_parent_), EntryType::DIRECTORY);
}

TEST_F(TestFilesystemPath, WorkingDirectory)
{
    EXPECT_FALSE(cwd_.empty());
    EXPECT_EQ(get_entry_type(cwd_), EntryType::DIRECTORY);
}

TEST_F(TestFilesystemPath, AbsolutePath)
{
    EXPECT_TRUE(is_absolute_path(process_));
    EXPECT_TRUE(is_absolute_path(cwd_));
    EXPECT_TRUE(is_absolute_path(process_parent_));
}

TEST_F(TestFilesystemPath, IsAbsolutePath)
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

TEST_F(TestFilesystemPath, BaseName)
{
    auto filename = get_stem(process_);
    auto extention = get_extension(process_);
    std::string fileWithExt = filename + extention;
    auto baseName = get_filename(process_);
    EXPECT_EQ(baseName, fileWithExt);
}

TEST_F(TestFilesystemPath, normalize_path)
{
    auto baseName = get_filename(process_);
    auto testPath = process_parent_ + PATH_SEP + "." + PATH_SEP + baseName;
    auto rstPath = normalize_path(testPath);
    EXPECT_EQ(process_, rstPath);
    EXPECT_TRUE(is_absolute_path(rstPath));
}

TEST_F(TestFilesystemPath, NormalizePath_WithDots)
{
    std::string test = "a/b/../c/./d";
    std::string expect(MAX_PATH_STD, '\0');
    auto len = snprintf(expect.data(), MAX_PATH_STD, "a%sc%sd", PATH_SEP, PATH_SEP);
    expect.resize(static_cast<size_t>(len));
    auto result = normalize_path(test);
    EXPECT_EQ(result, expect);
}

TEST_F(TestFilesystemPath, NormalizePath_EmptyPath)
{
    std::string result = normalize_path("");

    EXPECT_EQ(result, "");
}

TEST_F(TestFilesystemPath, JoinPaths_empty)
{
    EXPECT_EQ(join_paths({}), "");
}

TEST_F(TestFilesystemPath, JoinPaths_Success)
{
    std::vector<std::string> test = {"a", "b", "c"};
    std::string expect(MAX_PATH_STD, '\0');
    auto size = snprintf(expect.data(), MAX_PATH_STD, "a%sb%sc", PATH_SEP, PATH_SEP);
    expect.resize(static_cast<size_t>(size));
    EXPECT_EQ(join_paths(test), expect);
}

TEST_F(TestFilesystemPath, GetFilename)
{
    std::string out = "sentinel";
    EXPECT_EQ(get_filename("a/b/c.txt", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "c.txt");

    EXPECT_EQ(get_filename("a/b/", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_filename("", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_filename("a/b/c.txt"), "c.txt");
    EXPECT_EQ(get_filename(""), "");
}

TEST_F(TestFilesystemPath, GetFilenameInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string out = "sentinel";
    EXPECT_EQ(get_filename(invalid, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, "sentinel");
    EXPECT_EQ(get_filename(invalid), "");
}

TEST_F(TestFilesystemPath, GetStem)
{
    std::string out = "sentinel";
    EXPECT_EQ(get_stem("archive.tar.gz", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "archive.tar");

    EXPECT_EQ(get_stem(".gitignore", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, ".gitignore");

    EXPECT_EQ(get_stem("a/b/", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_stem("", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_stem("archive.tar.gz"), "archive.tar");
    EXPECT_EQ(get_stem(""), "");
}

TEST_F(TestFilesystemPath, GetStemInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string out = "sentinel";
    EXPECT_EQ(get_stem(invalid, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, "sentinel");
    EXPECT_EQ(get_stem(invalid), "");
}

TEST_F(TestFilesystemPath, GetExtension)
{
    std::string out = "sentinel";
    EXPECT_EQ(get_extension("a/b/c.txt", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, ".txt");

    EXPECT_EQ(get_extension("archive.tar.gz", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, ".gz");

    EXPECT_EQ(get_extension(".gitignore", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_extension("a/b/", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_extension("", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_extension("a/b/c.txt"), ".txt");
    EXPECT_EQ(get_extension("archive.tar.gz"), ".gz");
    EXPECT_EQ(get_extension(""), "");
}

TEST_F(TestFilesystemPath, GetExtensionInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string out = "sentinel";
    EXPECT_EQ(get_extension(invalid, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, "sentinel");
    EXPECT_EQ(get_extension(invalid), "");
}

}  // namespace utils_test::filesystem_test
