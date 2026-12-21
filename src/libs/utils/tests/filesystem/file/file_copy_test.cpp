/**
 * @file file_copy_test.cpp
 * @brief 文件复制接口测试：copy_file。
 */
#include "gtest/gtest.h"

#include <string>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "detail/file_test_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class FilesystemFileCopyTest : public FilesystemFileTestBase {};

TEST_F(FilesystemFileCopyTest, CopyFileSuccess)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    std::string text = "12345";

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, new_file), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(test_file_), read_text_file(new_file));
    EXPECT_EQ(get_file_size(test_file_), get_file_size(new_file));

    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileCopyTest, CopyFileOverwriteSuccess)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, new_file), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(new_file), "");
    EXPECT_EQ(get_file_size(new_file), 0);

    std::string text = "12345";
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, new_file, true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), read_text_file(new_file));
    EXPECT_EQ(get_file_size(test_file_), get_file_size(new_file));
    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileCopyTest, CopyFileSrcNonexistent)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    EXPECT_EQ(copy_file(test_file_, new_file), ERR_UTILS_NOT_FOUND);
}

TEST_F(FilesystemFileCopyTest, CopyFileSrcInvalid)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    EXPECT_EQ(copy_file(process_parent_, new_file), ERR_UTILS_NOT_FILE);
}

TEST_F(FilesystemFileCopyTest, CopyFileDstInvalid)
{
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_NE(copy_file(test_file_, process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileCopyTest, CopyFileSrcInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(copy_file(invalid, test_file_), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemFileCopyTest, CopyFileDstInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, invalid), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemFileCopyTest, CopyFileUnicodePath)
{
    const std::string src = join_paths({process_parent_, "文件_复制源"});
    const std::string dest = join_paths({process_parent_, "文件_复制目标"});
    ASSERT_FALSE(src.empty());
    ASSERT_FALSE(dest.empty());
    ASSERT_EQ(delete_file(src), ERR_COMM_SUCCESS);
    ASSERT_EQ(delete_file(dest), ERR_COMM_SUCCESS);

    ASSERT_EQ(create_file(src), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(src, "content"), ERR_COMM_SUCCESS);

    EXPECT_EQ(copy_file(src, dest), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(dest), "content");

    EXPECT_EQ(delete_file(src), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(dest), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileCopyTest, CopyFileDstAlreadyExists)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, new_file), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(new_file), "");
    EXPECT_EQ(get_file_size(new_file), 0);
    std::string text = "1234";
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);
    EXPECT_NE(copy_file(test_file_, new_file, false), ERR_COMM_SUCCESS);
    EXPECT_NE(read_text_file(test_file_), read_text_file(new_file));
    EXPECT_NE(get_file_size(test_file_), get_file_size(new_file));
    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);
}

}  // namespace utils_test::filesystem_test
