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

#include "test_filesystem_utils_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class TestFilesystemUtilsPath : public TestFilesystemUtilsBase {};

TEST_F(TestFilesystemUtilsPath, ProcessPath)
{
    EXPECT_FALSE(m_process.empty());
    EXPECT_EQ(fs_type(m_process), EntryType::FILE);
}

TEST_F(TestFilesystemUtilsPath, ProcessDir)
{
    EXPECT_FALSE(m_processDir.empty());
    EXPECT_EQ(fs_type(m_processDir), EntryType::DIRECTORY);
}

TEST_F(TestFilesystemUtilsPath, WorkingDirectory)
{
    EXPECT_FALSE(m_workDir.empty());
    EXPECT_EQ(fs_type(m_workDir), EntryType::DIRECTORY);
}

TEST_F(TestFilesystemUtilsPath, AbsolutePath)
{
    EXPECT_TRUE(is_absolute_path(m_process));
    EXPECT_TRUE(is_absolute_path(m_workDir));
    EXPECT_TRUE(is_absolute_path(m_processDir));
}

TEST_F(TestFilesystemUtilsPath, ToAbsolute)
{
    auto baseName = get_filename(m_process);
    std::string relPah = std::string(".") + PATH_SEP + baseName;
    EXPECT_FALSE(is_absolute_path(relPah));
    auto absFile = fs_abs(relPah, m_processDir);
    EXPECT_TRUE(is_absolute_path(absFile));
    EXPECT_EQ(fs_type(m_process), EntryType::FILE);
}

TEST_F(TestFilesystemUtilsPath, MakeAbsolutePath_EmptyPathUsesBaseDir)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("", m_workDir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, m_workDir);
}

TEST_F(TestFilesystemUtilsPath, MakeAbsolutePath_EmptyPathUsesCurrentWorkingDirectory)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("", "", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, m_workDir);
}

TEST_F(TestFilesystemUtilsPath, MakeAbsolutePath_EmptyPathWithRelativeBaseDir)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("", "sub", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({m_workDir, "sub"}));
}

TEST_F(TestFilesystemUtilsPath, MakeAbsolutePath_JoinsRelativePathWithBaseDir)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("sub/a.txt", m_workDir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({m_workDir, "sub", "a.txt"}));
}

TEST_F(TestFilesystemUtilsPath, MakeAbsolutePath_ResolvesRelativeBaseDirFromCwd)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("a.txt", "sub", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({m_workDir, "sub", "a.txt"}));
}

TEST_F(TestFilesystemUtilsPath, MakeAbsolutePath_AbsolutePathIgnoresBaseDir)
{
    std::string out;
    ASSERT_EQ(make_absolute_path(m_process, m_workDir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, m_process);
}

TEST_F(TestFilesystemUtilsPath, MakeAbsolutePath_FoldsDotSegments)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("a/./b/../c.txt", m_workDir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({m_workDir, "a", "c.txt"}));
}

TEST_F(TestFilesystemUtilsPath, MakeAbsolutePath_TwoArgUsesCurrentWorkingDirectory)
{
    std::string out;
    ASSERT_EQ(make_absolute_path("rel.txt", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, fs_join({m_workDir, "rel.txt"}));
}

TEST_F(TestFilesystemUtilsPath, BaseName)
{
    auto filename = get_filename_stem(m_process);
    auto extention = get_extension(m_process);
    std::string fileWithExt = filename + extention;
    auto baseName = get_filename(m_process);
    EXPECT_EQ(baseName, fileWithExt);
}

TEST_F(TestFilesystemUtilsPath, normalize_path)
{
    auto baseName = get_filename(m_process);
    auto testPath = m_processDir + PATH_SEP + "." + PATH_SEP + baseName;
    auto rstPath = fs_normalize(testPath);
    EXPECT_EQ(m_process, rstPath);
    EXPECT_TRUE(is_absolute_path(rstPath));
}

TEST_F(TestFilesystemUtilsPath, NormalizePath_WithDots)
{
    std::string test = "a/b/../c/./d";
    std::string expect(MAX_PATH_STD, '\0');
    auto len = snprintf(expect.data(), MAX_PATH_STD, "a%sc%sd", PATH_SEP, PATH_SEP);
    expect.resize(static_cast<size_t>(len));
    auto result = fs_normalize(test);
    EXPECT_EQ(result, expect);
}

TEST_F(TestFilesystemUtilsPath, NormalizePath_EmptyPath)
{
    std::string result = fs_normalize("");

    EXPECT_EQ(result, "");
}

TEST_F(TestFilesystemUtilsPath, JoinPaths_empty)
{
    EXPECT_EQ(fs_join({}), "");
}

TEST_F(TestFilesystemUtilsPath, JoinPaths_Success)
{
    std::vector<std::string> test = {"a", "b", "c"};
    std::string expect(MAX_PATH_STD, '\0');
    auto size = snprintf(expect.data(), MAX_PATH_STD, "a%sb%sc", PATH_SEP, PATH_SEP);
    expect.resize(static_cast<size_t>(size));
    EXPECT_EQ(fs_join(test), expect);
}

}  // namespace utils_test::filesystem_test
