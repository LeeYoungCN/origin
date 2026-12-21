/**
 * @file file_rename_test.cpp
 * @brief 文件重命名接口测试：rename_file。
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

class FilesystemFileRenameTest : public FilesystemFileTestBase {};

TEST_F(FilesystemFileRenameTest, RenameFileSuccess)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    EXPECT_EQ(rename_file(test_file_, new_file), ERR_COMM_SUCCESS);

    EXPECT_FALSE(is_file(test_file_));
    EXPECT_TRUE(is_file(new_file));

    EXPECT_EQ(read_text_file(new_file), text);
    EXPECT_EQ(get_file_size(new_file), text.size());

    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileRenameTest, RenameFileDestAlreadyExists)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(create_file(new_file), ERR_COMM_SUCCESS);

    EXPECT_TRUE(is_file(test_file_));
    EXPECT_TRUE(is_file(new_file));

    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    EXPECT_NE(rename_file(test_file_, new_file), ERR_COMM_SUCCESS);

    EXPECT_TRUE(is_file(test_file_));

    EXPECT_EQ(read_text_file(new_file), "");
    EXPECT_EQ(get_file_size(new_file), 0);

    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileRenameTest, RenameFileOverwrite)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(create_file(new_file), ERR_COMM_SUCCESS);

    EXPECT_TRUE(is_file(test_file_));
    EXPECT_TRUE(is_file(new_file));

    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    EXPECT_EQ(rename_file(test_file_, new_file, true), ERR_COMM_SUCCESS);

    EXPECT_FALSE(is_file(test_file_));
    EXPECT_TRUE(is_file(new_file));

    EXPECT_EQ(read_text_file(new_file), text);
    EXPECT_EQ(get_file_size(new_file), text.size());

    EXPECT_EQ(delete_file(new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileRenameTest, RenameFileSrcNonexistent)
{
    std::string new_file = process_parent_ + kPathSep + "file2";

    EXPECT_NE(rename_file(test_file_, new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileRenameTest, RenameFileSrcInvalid)
{
    std::string new_file = process_parent_ + kPathSep + "file2";

    EXPECT_NE(rename_file(process_parent_, new_file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileRenameTest, RenameFileSrcInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string new_file = process_parent_ + kPathSep + "file2";

    EXPECT_EQ(rename_file(invalid, new_file), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemFileRenameTest, RenameFileDestInvalid)
{
    std::string new_file = process_parent_ + kPathSep + "file2";
    std::string text = "12345";

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    EXPECT_NE(rename_file(test_file_, process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileRenameTest, RenameFileDestInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));

    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(rename_file(test_file_, invalid), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemFileRenameTest, RenameFileUnicodePath)
{
    const std::string src = join_paths({process_parent_, "文件_重命名源"});
    const std::string dest = join_paths({process_parent_, "文件_重命名目标"});
    ASSERT_FALSE(src.empty());
    ASSERT_FALSE(dest.empty());
    ASSERT_EQ(delete_file(src), ERR_COMM_SUCCESS);
    ASSERT_EQ(delete_file(dest), ERR_COMM_SUCCESS);

    ASSERT_EQ(create_file(src), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(src, "content"), ERR_COMM_SUCCESS);

    EXPECT_EQ(rename_file(src, dest), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_file(src));
    EXPECT_TRUE(is_file(dest));
    EXPECT_EQ(read_text_file(dest), "content");

    EXPECT_EQ(delete_file(dest), ERR_COMM_SUCCESS);
}

}  // namespace utils_test::filesystem_test
