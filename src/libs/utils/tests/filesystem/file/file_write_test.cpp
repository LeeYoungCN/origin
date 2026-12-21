/**
 * @file file_write_test.cpp
 * @brief 文件写入接口测试：write_text_file、write_binary_file。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <string>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/macros/compiler.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "detail/file_test_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class FilesystemFileWriteTest : public FilesystemFileTestBase {};

TEST_F(FilesystemFileWriteTest, WriteTextFileSuccess)
{
    std::string text = "1234";
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), text);
    EXPECT_EQ(get_file_size(test_file_), text.size());
}

TEST_F(FilesystemFileWriteTest, WriteTextFileOverwriteSuccess)
{
    std::string text = "1234";
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);

    EXPECT_EQ(write_text_file(test_file_, text, true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), text);
    EXPECT_EQ(get_file_size(test_file_), text.size());

    EXPECT_EQ(write_text_file(test_file_, text, true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), text);
    EXPECT_EQ(get_file_size(test_file_), text.size());
}

TEST_F(FilesystemFileWriteTest, WriteTextFileAppendSuccess)
{
    std::string text = "1234\n";
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);

    EXPECT_EQ(write_text_file(test_file_, text, false), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), text);
#if OS_WINDOWS
    EXPECT_EQ(get_file_size(test_file_), text.length() + 1);
#else
    EXPECT_EQ(get_file_size(test_file_), text.length());
#endif

    EXPECT_EQ(write_text_file(test_file_, text, false), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), text + text);
#if OS_WINDOWS
    EXPECT_EQ(get_file_size(test_file_), 2 * (text.length() + 1));
#else
    EXPECT_EQ(get_file_size(test_file_), 2 * (text.length()));
#endif
}

TEST_F(FilesystemFileWriteTest, WriteTextFileCreatesFile)
{
    ASSERT_FALSE(is_file(test_file_));
    EXPECT_EQ(write_text_file(test_file_, "text"), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), "text");
}

TEST_F(FilesystemFileWriteTest, WriteTextFileCreatesFileWithOverwrite)
{
    ASSERT_FALSE(is_file(test_file_));
    EXPECT_EQ(write_text_file(test_file_, "text", true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), "text");
}

TEST_F(FilesystemFileWriteTest, WriteTextFileTargetInvalid)
{
    EXPECT_EQ(write_text_file(process_parent_, ""), ERR_UTILS_NOT_FILE);
}

TEST_F(FilesystemFileWriteTest, WriteTextFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(write_text_file(invalid, ""), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemFileWriteTest, WriteTextFileUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_写入文本"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    ASSERT_EQ(create_file(file), ERR_COMM_SUCCESS);

    ASSERT_EQ(write_text_file(file, "text"), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(file), "text");

    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileCreatesFile)
{
    ASSERT_FALSE(is_file(test_file_));
    const std::string raw("\x1A\r\n\x00\xFF", 5);
    EXPECT_EQ(write_binary_file(test_file_, raw), ERR_COMM_SUCCESS);
    EXPECT_EQ(get_file_size(test_file_), raw.size());
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>(raw.begin(), raw.end()));
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileOverwriteSuccess)
{
    ASSERT_TRUE(write_file_bytes(test_file_, "old"));
    const std::string expected = "new";
    EXPECT_EQ(write_binary_file(test_file_, expected), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>(expected.begin(), expected.end()));
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileAppendSuccess)
{
    ASSERT_TRUE(write_file_bytes(test_file_, "old"));
    EXPECT_EQ(write_binary_file(test_file_, "new", false), ERR_COMM_SUCCESS);
    const std::string expected = "oldnew";
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>(expected.begin(), expected.end()));
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileAppendCreatesFile)
{
    ASSERT_FALSE(is_file(test_file_));
    const std::string expected = "data";
    EXPECT_EQ(write_binary_file(test_file_, expected, false), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>(expected.begin(), expected.end()));
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileEmptyContent)
{
    ASSERT_FALSE(is_file(test_file_));
    EXPECT_EQ(write_binary_file(test_file_, ""), ERR_COMM_SUCCESS);
    EXPECT_EQ(get_file_size(test_file_), 0);
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>{});
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileTargetInvalid)
{
    EXPECT_EQ(write_binary_file(process_parent_, ""), ERR_UTILS_NOT_FILE);
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(write_binary_file(invalid, ""), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_写入二进制"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    const std::string expected = "data";
    ASSERT_EQ(write_binary_file(file, expected), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_binary_file(file), std::vector<uint8_t>(expected.begin(), expected.end()));
    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileWriteTest, WriteBinaryFileMissingParentFails)
{
    const std::string dir = join_paths({process_parent_, "missing_binary_dir"});
    ASSERT_FALSE(dir.empty());
    ASSERT_EQ(delete_directory(dir), ERR_COMM_SUCCESS);
    const std::string file = join_paths({dir, "file"});
    ASSERT_FALSE(file.empty());
    EXPECT_NE(write_binary_file(file, "data"), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_file(file));
}

}  // namespace utils_test::filesystem_test
