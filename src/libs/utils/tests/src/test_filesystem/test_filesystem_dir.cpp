/**
 * @file test_filesystem_dir.cpp
 * @brief test_filesystem_dir 测试。
 */
#include "gtest/gtest.h"

#include <string>

#include "origin/common/common_error_code.h"
#include "origin/common/macros/compiler.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class TestFilesystemDir : public TestFilesystemBase {
protected:
    void SetUp() override;
    void TearDown() override;

protected:
    std::string test_dir1_;
    std::string test_dir2_;
};

void TestFilesystemDir::SetUp()
{
    TestFilesystemBase::SetUp();

    EXPECT_EQ(
        make_absolute_path("./test_dir1_" + std::to_string(pid_), process_parent_, test_dir1_),
        ERR_COMM_SUCCESS);
    EXPECT_EQ(make_absolute_path("./test_dir2_" + std::to_string(pid_), test_dir1_, test_dir2_),
              ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_dir(test_dir1_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(test_dir1_));
}

void TestFilesystemDir::TearDown()
{
    EXPECT_EQ(delete_dir(test_dir1_, true), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemDir, DirExistsExistingDirectory)
{
    EXPECT_TRUE(dir_exists(process_parent_));
}

TEST_F(TestFilesystemDir, DirExistsMissingPath)
{
    EXPECT_FALSE(dir_exists(test_dir1_));
}

TEST_F(TestFilesystemDir, DirExistsNonDirectory)
{
    EXPECT_FALSE(dir_exists(process_));
}

TEST_F(TestFilesystemDir, CreateDirExistingDirectory)
{
    EXPECT_EQ(create_dir(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemDir, CreateDirNonDirectory)
{
    EXPECT_EQ(create_dir(process_), ERR_UTILS_NOT_DIRECTORY);
}

TEST_F(TestFilesystemDir, CreateDirNonRecursiveExistingParent)
{
    EXPECT_EQ(create_dir(test_dir1_, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(test_dir2_));
    EXPECT_EQ(create_dir(test_dir2_, false), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(test_dir2_));
}

TEST_F(TestFilesystemDir, CreateDirNonRecursiveMissingParent)
{
    EXPECT_EQ(create_dir(test_dir2_, false), ERR_UTILS_NOT_FOUND);
    EXPECT_FALSE(dir_exists(test_dir2_));
}

TEST_F(TestFilesystemDir, CreateDirRecursiveCreatesParents)
{
    EXPECT_FALSE(dir_exists(test_dir1_));
    EXPECT_EQ(create_dir(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(test_dir2_));
}

TEST_F(TestFilesystemDir, DeleteDirMissingPath)
{
    EXPECT_EQ(delete_dir(test_dir1_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemDir, DeleteDirPathUnderFile)
{
    EXPECT_EQ(delete_dir(process_ + "/nonexistent"), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemDir, DeleteDirNonDirectory)
{
    EXPECT_EQ(delete_dir(process_), ERR_UTILS_NOT_DIRECTORY);
}

#if OS_WINDOWS
TEST_F(TestFilesystemDir, CreateDirInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(create_dir(invalid), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(create_dir(invalid, false), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemDir, DeleteDirInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(delete_dir(invalid), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(delete_dir(invalid, false), ERR_UTILS_PATH_UTF8_INVALID);
}
#endif

TEST_F(TestFilesystemDir, CreateAndDeleteUnicodePath)
{
    const std::string dir = join_paths({test_dir1_, "目录_测试"});
    ASSERT_FALSE(dir.empty());
    EXPECT_EQ(create_dir(dir, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(dir));
    EXPECT_EQ(delete_dir(dir, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(dir));
}

TEST_F(TestFilesystemDir, DeleteDirNonRecursiveNonEmptyFails)
{
    EXPECT_EQ(create_dir(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(test_dir2_));

    EXPECT_EQ(delete_dir(test_dir1_, false), ERR_UTILS_DIR_NOT_EMPTY);

    EXPECT_TRUE(dir_exists(test_dir1_));
}

TEST_F(TestFilesystemDir, DeleteDirNonRecursiveEmptyDirectories)
{
    EXPECT_EQ(create_dir(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(test_dir2_));

    EXPECT_EQ(delete_dir(test_dir2_, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(test_dir2_));

    EXPECT_EQ(delete_dir(test_dir1_, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(test_dir1_));
}

TEST_F(TestFilesystemDir, DeleteDirRecursiveNonEmptyDirectory)
{
    EXPECT_EQ(create_dir(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(test_dir2_));

    EXPECT_EQ(delete_dir(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(test_dir2_));
}

}  // namespace utils_test::filesystem_test
