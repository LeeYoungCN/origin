/**
 * @file file_lifecycle_test.cpp
 * @brief 文件生命周期接口测试：create_file、delete_file。
 */
#include "gtest/gtest.h"

#include <string>

#include "origin/common/common_error_code.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "detail/file_test_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class FilesystemFileLifecycleTest : public FilesystemFileTestBase {};

TEST_F(FilesystemFileLifecycleTest, CreateFileAlreadyExists)
{
    EXPECT_EQ(create_file(process_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileLifecycleTest, CreateFileTypeInvalid)
{
    EXPECT_NE(create_file(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileLifecycleTest, CreateFileSuccess)
{
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileLifecycleTest, CreateFileDirectoryNonexistent)
{
    std::string new_file;
    EXPECT_EQ(make_absolute_path(test_filename_, process_parent_ + "/nonexistent", new_file),
              ERR_COMM_SUCCESS);
    EXPECT_NE(create_file(new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileLifecycleTest, CreateFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(create_file(invalid), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemFileLifecycleTest, DeleteFileDirectoryNonexistent)
{
    std::string new_file;
    EXPECT_EQ(make_absolute_path(test_filename_, process_parent_ + "/nonexistent", new_file),
              ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileLifecycleTest, DeleteFileTypeInvalid)
{
    EXPECT_NE(delete_file(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileLifecycleTest, DeleteFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(delete_file(invalid), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemFileLifecycleTest, DeleteFileIdempotent)
{
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(test_file_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileLifecycleTest, CreateAndDeleteFileUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_测试"});
    ASSERT_FALSE(file.empty());
    EXPECT_EQ(create_file(file), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_file(file));
    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_file(file));
}

}  // namespace utils_test::filesystem_test
