/**
 * @file test_file_read.cpp
 * @brief 文件读取接口测试：read_text_file、read_binary_file。
 */
#include "gtest/gtest.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/common_error_code.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "file_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class TestFilesystemFileRead : public TestFilesystemFileBase {};

TEST_F(TestFilesystemFileRead, ReadFileSuccess)
{
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), "");
    EXPECT_EQ(get_file_size(test_file_), 0);
}

TEST_F(TestFilesystemFileRead, ReadFileTargetInvalid)
{
    EXPECT_EQ(read_text_file(process_parent_), "");
}

TEST_F(TestFilesystemFileRead, ReadFileNonexistent)
{
    EXPECT_EQ(read_text_file(test_file_), "");
}

TEST_F(TestFilesystemFileRead, ReadTextFileFailurePreservesOutput)
{
    std::string content = "unchanged";
    EXPECT_EQ(read_text_file(test_file_, content), ERR_UTILS_NOT_FOUND);
    EXPECT_EQ(content, "unchanged");
}

TEST_F(TestFilesystemFileRead, ReadTextFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string content;

    EXPECT_EQ(read_text_file(invalid, content), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFileRead, ReadBinaryFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::vector<uint8_t> content;

    EXPECT_EQ(read_binary_file(invalid, content), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFileRead, ReadTextFileUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_读取文本"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    ASSERT_TRUE(write_file_bytes(file, "text"));

    std::string content;
    ASSERT_EQ(read_text_file(file, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, "text");

    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFileRead, ReadBinaryFileUnicodePath)
{
    const std::string raw("\x1A\r\n\x00", 4);
    const std::string file = join_paths({process_parent_, "文件_读取二进制"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    ASSERT_TRUE(write_file_bytes(file, raw));

    std::vector<uint8_t> content;
    ASSERT_EQ(read_binary_file(file, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, std::vector<uint8_t>(raw.begin(), raw.end()));

    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFileRead, ReadBinaryFilePreservesBinaryContent)
{
    const std::string raw("\x1A\r\n\x00", 4);
    ASSERT_TRUE(write_file_bytes(test_file_, raw));

    std::vector<uint8_t> content;
    ASSERT_EQ(read_binary_file(test_file_, content), ERR_COMM_SUCCESS);
    ASSERT_EQ(content.size(), raw.size());
    EXPECT_EQ(content, std::vector<uint8_t>(raw.begin(), raw.end()));
}

TEST_F(TestFilesystemFileRead, ReadTextFileLargeContent)
{
    const std::string expected(10000, 'x');
    ASSERT_TRUE(write_file_bytes(test_file_, expected));

    std::string content;
    ASSERT_EQ(read_text_file(test_file_, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, expected);
}

TEST_F(TestFilesystemFileRead, ReadBinaryFileLargeContent)
{
    std::string raw;
    raw.reserve(10000);
    for (std::size_t i = 0; i < 10000; ++i) {
        raw.push_back(static_cast<char>(i % 256));
    }
    ASSERT_TRUE(write_file_bytes(test_file_, raw));

    std::vector<uint8_t> content;
    ASSERT_EQ(read_binary_file(test_file_, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, std::vector<uint8_t>(raw.begin(), raw.end()));
}

TEST_F(TestFilesystemFileRead, ReadTextFileAcceptsNonTerminatedView)
{
    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(test_file_, "abc"), ERR_COMM_SUCCESS);

    std::string backed = test_file_ + "GARBAGE";
    std::string_view const path(backed.data(), test_file_.size());

    std::string content;
    ASSERT_EQ(read_text_file(path, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, "abc");
}

}  // namespace utils_test::filesystem_test
