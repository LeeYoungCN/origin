/**
 * @file filesystem_test.cpp
 * @brief 文件系统路径操作测试。
 */
#include "gtest/gtest.h"

#include <cstddef>
#include <cstdio>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class TestFilesystemPath : public TestFilesystemBase {};

TEST_F(TestFilesystemPath, ProcessPath)
{
    EXPECT_FALSE(process_.empty());
    EXPECT_EQ(fs_type(process_), EntryType::FILE);
}

TEST_F(TestFilesystemPath, ProcessDir)
{
    EXPECT_FALSE(process_parent_.empty());
    EXPECT_EQ(fs_type(process_parent_), EntryType::DIRECTORY);
}

TEST_F(TestFilesystemPath, WorkingDirectory)
{
    EXPECT_FALSE(cwd_.empty());
    EXPECT_EQ(fs_type(cwd_), EntryType::DIRECTORY);
}

TEST_F(TestFilesystemPath, AbsolutePath)
{
    EXPECT_TRUE(is_absolute_path(process_));
    EXPECT_TRUE(is_absolute_path(cwd_));
    EXPECT_TRUE(is_absolute_path(process_parent_));
}

TEST_F(TestFilesystemPath, ToAbsolute)
{
    auto baseName = get_filename(process_);
    std::string relPah = std::string(".") + PATH_SEP + baseName;
    EXPECT_FALSE(is_absolute_path(relPah));
    auto absFile = fs_abs(relPah, process_parent_);
    EXPECT_TRUE(is_absolute_path(absFile));
    EXPECT_EQ(fs_type(process_), EntryType::FILE);
}

TEST_F(TestFilesystemPath, MakeAbsolutePath_EmptyPathUsesBaseDir)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("", cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, cwd_);
}

TEST_F(TestFilesystemPath, MakeAbsolutePath_EmptyPathUsesCurrentWorkingDirectory)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("", "", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, cwd_);
}

TEST_F(TestFilesystemPath, MakeAbsolutePath_EmptyPathWithRelativeBaseDir)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("", "sub", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({cwd_, "sub"}));
}

TEST_F(TestFilesystemPath, MakeAbsolutePath_JoinsRelativePathWithBaseDir)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("sub/a.txt", cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({cwd_, "sub", "a.txt"}));
}

TEST_F(TestFilesystemPath, MakeAbsolutePath_ResolvesRelativeBaseDirFromCwd)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("a.txt", "sub", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({cwd_, "sub", "a.txt"}));
}

TEST_F(TestFilesystemPath, MakeAbsolutePath_AbsolutePathIgnoresBaseDir)
{
    std::string out;
    ASSERT_EQ(make_absolute_path(process_, cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, process_);
}

TEST_F(TestFilesystemPath, MakeAbsolutePath_FoldsDotSegments)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("a/./b/../c.txt", cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({cwd_, "a", "c.txt"}));
}

TEST_F(TestFilesystemPath, MakeAbsolutePath_TwoArgUsesCurrentWorkingDirectory)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("rel.txt", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({cwd_, "rel.txt"}));
}

TEST_F(TestFilesystemPath, BaseName)
{
    auto filename = get_filename_stem(process_);
    auto extention = get_extension(process_);
    std::string fileWithExt = filename + extention;
    auto baseName = get_filename(process_);
    EXPECT_EQ(baseName, fileWithExt);
}

TEST_F(TestFilesystemPath, normalize_path)
{
    auto baseName = get_filename(process_);
    auto testPath = process_parent_ + PATH_SEP + "." + PATH_SEP + baseName;
    auto rstPath = fs_normalize(testPath);
    EXPECT_EQ(process_, rstPath);
    EXPECT_TRUE(is_absolute_path(rstPath));
}

TEST_F(TestFilesystemPath, NormalizePath_WithDots)
{
    std::string test = "a/b/../c/./d";
    std::string expect(MAX_PATH_STD, '\0');
    auto len = snprintf(expect.data(), MAX_PATH_STD, "a%sc%sd", PATH_SEP, PATH_SEP);
    expect.resize(static_cast<size_t>(len));
    auto result = fs_normalize(test);
    EXPECT_EQ(result, expect);
}

TEST_F(TestFilesystemPath, NormalizePath_EmptyPath)
{
    std::string result = fs_normalize("");

    EXPECT_EQ(result, "");
}

TEST_F(TestFilesystemPath, JoinPaths_empty)
{
    EXPECT_EQ(fs_join({}), "");
}

TEST_F(TestFilesystemPath, JoinPaths_Success)
{
    std::vector<std::string> test = {"a", "b", "c"};
    std::string expect(MAX_PATH_STD, '\0');
    auto size = snprintf(expect.data(), MAX_PATH_STD, "a%sb%sc", PATH_SEP, PATH_SEP);
    expect.resize(static_cast<size_t>(size));
    EXPECT_EQ(fs_join(test), expect);
}

}  // namespace utils_test::filesystem_test
