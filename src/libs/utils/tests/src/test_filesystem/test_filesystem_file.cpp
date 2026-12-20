/**
 * @file test_filesystem_file.cpp
 * @brief 文件系统文件操作测试。
 */
#include "gtest/gtest.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/macros/compiler.h"

#if !OS_WINDOWS
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "origin/common/types/date_time_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

namespace {

// 测试写入也用 UTF-8 路径，避免 Windows 下 std::ofstream(std::string) 按 ACP 解释。
std::filesystem::path to_filesystem_path(const std::string& utf8_path)
{
    const auto* data = reinterpret_cast<const char8_t*>(utf8_path.data());
    return std::u8string(data, utf8_path.size());
}

bool write_file_bytes(const std::string& utf8_path, std::string_view content)
{
    std::ofstream file(to_filesystem_path(utf8_path), std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    file.write(content.data(), static_cast<std::streamsize>(content.size()));
    file.close();
    return !file.fail();
}

}  // namespace

class TestFilesystemFile : public TestFilesystemBase {
protected:
    void SetUp() override;
    void TearDown() override;

protected:
    std::string test_file_;
    std::string test_filename_{"test_file"};
};

void TestFilesystemFile::SetUp()
{
    TestFilesystemBase::SetUp();
    EXPECT_EQ(make_absolute_path(test_filename_, process_parent_, test_file_), ERR_COMM_SUCCESS);
}

void TestFilesystemFile::TearDown()
{
    TestFilesystemBase::TearDown();
    EXPECT_EQ(delete_file(test_file_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, IsFile)
{
    EXPECT_TRUE(is_file(process_));
}

TEST_F(TestFilesystemFile, IsFileNonexistent)
{
    EXPECT_FALSE(is_file(test_file_));
}

TEST_F(TestFilesystemFile, IsFileTypeInvalid)
{
    EXPECT_FALSE(is_file(process_parent_));
}

TEST_F(TestFilesystemFile, IsFileErrorCode)
{
    bool out = false;
    EXPECT_EQ(is_file(process_, out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);

    out = true;
    EXPECT_EQ(is_file(process_parent_, out), ERR_COMM_SUCCESS);
    EXPECT_FALSE(out);

    out = true;
    EXPECT_EQ(is_file(test_file_, out), ERR_COMM_SUCCESS);
    EXPECT_FALSE(out);

    out = true;
    EXPECT_EQ(is_file(process_ + "/nonexistent", out), ERR_COMM_SUCCESS);
    EXPECT_FALSE(out);
}

TEST_F(TestFilesystemFile, IsFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    bool out = true;
    EXPECT_EQ(is_file(invalid, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_TRUE(out);
}

TEST_F(TestFilesystemFile, QueryErrorPropagates)
{
#if OS_WINDOWS
    GTEST_SKIP() << "Cannot trigger symlink_status failure on Windows without ACL changes";
#else
    if (geteuid() == 0) {
        GTEST_SKIP() << "root ignores directory permission bits";
    }
    const std::string dir = join_paths({cwd_, "origin_perm_error_dir_" + std::to_string(pid_)});
    (void)delete_directory(dir, true);
    ASSERT_EQ(create_directory(dir, true), ERR_COMM_SUCCESS);
    const std::string child = join_paths({dir, "child.txt"});
    ASSERT_EQ(::chmod(dir.c_str(), 0), 0);

    bool out = true;
    EXPECT_EQ(is_file(child, out), ERR_UTILS_PERMISSION_DENIED);
    EXPECT_TRUE(out);

    FileSize size = 0;
    EXPECT_EQ(get_file_size(child, size), ERR_UTILS_PERMISSION_DENIED);

    std::string content = "keep";
    EXPECT_EQ(read_text_file(child, content), ERR_UTILS_PERMISSION_DENIED);
    EXPECT_EQ(content, "keep");

    ASSERT_EQ(::chmod(dir.c_str(), 0700), 0);
    EXPECT_EQ(delete_directory(dir, true), ERR_COMM_SUCCESS);
#endif
}

TEST_F(TestFilesystemFile, GetFileSizeSuccess)
{
    const std::string text = "1234";
    ASSERT_FALSE(is_file(test_file_));
    ASSERT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    FileSize size = 0;
    EXPECT_EQ(get_file_size(test_file_, size), ERR_COMM_SUCCESS);
    EXPECT_EQ(size, text.size());
}

TEST_F(TestFilesystemFile, GetFileSizeMissing)
{
    ASSERT_FALSE(is_file(test_file_));

    FileSize size = 42;
    EXPECT_EQ(get_file_size(test_file_, size), ERR_UTILS_NOT_FOUND);
    EXPECT_EQ(size, 42);
}

TEST_F(TestFilesystemFile, GetFileSizeDirectory)
{
    FileSize size = 42;
    EXPECT_EQ(get_file_size(process_parent_, size), ERR_UTILS_NOT_FILE);
    EXPECT_EQ(size, 42);
}

TEST_F(TestFilesystemFile, GetFileSizeInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    FileSize size = 42;
    EXPECT_EQ(get_file_size(invalid, size), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(size, 42);
}

TEST_F(TestFilesystemFile, CreateFileAlreadyExists)
{
    EXPECT_EQ(create_file(process_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, CreateFileTypeInvalid)
{
    EXPECT_NE(create_file(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, CreateFileSuccess)
{
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, CreateFileDirectoryNonexistent)
{
    std::string newFile;
    EXPECT_EQ(make_absolute_path(test_filename_, process_parent_ + "/nonexistent", newFile),
              ERR_COMM_SUCCESS);
    EXPECT_NE(create_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, CreateFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(create_file(invalid), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, DeleteFileDirectoryNonexistent)
{
    std::string newFile;
    EXPECT_EQ(make_absolute_path(test_filename_, process_parent_ + "/nonexistent", newFile),
              ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, DeleteFileTypeInvalid)
{
    EXPECT_NE(delete_file(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, DeleteFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(delete_file(invalid), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, DeleteFileIdempotent)
{
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(test_file_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, ReadFileSuccess)
{
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), "");
    EXPECT_EQ(get_file_size(test_file_), 0);
}

TEST_F(TestFilesystemFile, ReadFileTargetInvalid)
{
    EXPECT_EQ(read_text_file(process_parent_), "");
}

TEST_F(TestFilesystemFile, ReadFileNonexistent)
{
    EXPECT_EQ(read_text_file(test_file_), "");
}

TEST_F(TestFilesystemFile, ReadTextFileFailurePreservesOutput)
{
    std::string content = "unchanged";
    EXPECT_EQ(read_text_file(test_file_, content), ERR_UTILS_NOT_FOUND);
    EXPECT_EQ(content, "unchanged");
}

TEST_F(TestFilesystemFile, ReadTextFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string content;

    EXPECT_EQ(read_text_file(invalid, content), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, ReadBinaryFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::vector<uint8_t> content;

    EXPECT_EQ(read_binary_file(invalid, content), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, ReadTextFileUnicodePath)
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

TEST_F(TestFilesystemFile, ReadBinaryFileUnicodePath)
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

TEST_F(TestFilesystemFile, ReadBinaryFilePreservesBinaryContent)
{
    const std::string raw("\x1A\r\n\x00", 4);
    ASSERT_TRUE(write_file_bytes(test_file_, raw));

    std::vector<uint8_t> content;
    ASSERT_EQ(read_binary_file(test_file_, content), ERR_COMM_SUCCESS);
    ASSERT_EQ(content.size(), raw.size());
    EXPECT_EQ(content, std::vector<uint8_t>(raw.begin(), raw.end()));
}

TEST_F(TestFilesystemFile, ReadTextFileLargeContent)
{
    const std::string expected(10000, 'x');
    ASSERT_TRUE(write_file_bytes(test_file_, expected));

    std::string content;
    ASSERT_EQ(read_text_file(test_file_, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, expected);
}

TEST_F(TestFilesystemFile, ReadBinaryFileLargeContent)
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

TEST_F(TestFilesystemFile, WriteTextFileSuccess)
{
    std::string text = "1234";
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), text);
    EXPECT_EQ(get_file_size(test_file_), text.size());
}

TEST_F(TestFilesystemFile, WriteTextFileOverwriteSuccess)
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

TEST_F(TestFilesystemFile, WriteTextFileAppendSuccess)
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

TEST_F(TestFilesystemFile, WriteTextFileCreatesFile)
{
    ASSERT_FALSE(is_file(test_file_));
    EXPECT_EQ(write_text_file(test_file_, "text"), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), "text");
}

TEST_F(TestFilesystemFile, WriteTextFileCreatesFileWithOverwrite)
{
    ASSERT_FALSE(is_file(test_file_));
    EXPECT_EQ(write_text_file(test_file_, "text", true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), "text");
}

TEST_F(TestFilesystemFile, WriteTextFileTargetInvalid)
{
    EXPECT_EQ(write_text_file(process_parent_, ""), ERR_UTILS_NOT_FILE);
}

TEST_F(TestFilesystemFile, WriteTextFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(write_text_file(invalid, ""), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, WriteTextFileUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_写入文本"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    ASSERT_EQ(create_file(file), ERR_COMM_SUCCESS);

    ASSERT_EQ(write_text_file(file, "text"), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(file), "text");

    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, WriteBinaryFileCreatesFile)
{
    ASSERT_FALSE(is_file(test_file_));
    const std::string raw("\x1A\r\n\x00\xFF", 5);
    EXPECT_EQ(write_binary_file(test_file_, raw), ERR_COMM_SUCCESS);
    EXPECT_EQ(get_file_size(test_file_), raw.size());
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>(raw.begin(), raw.end()));
}

TEST_F(TestFilesystemFile, WriteBinaryFileOverwriteSuccess)
{
    ASSERT_TRUE(write_file_bytes(test_file_, "old"));
    const std::string expected = "new";
    EXPECT_EQ(write_binary_file(test_file_, expected), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>(expected.begin(), expected.end()));
}

TEST_F(TestFilesystemFile, WriteBinaryFileAppendSuccess)
{
    ASSERT_TRUE(write_file_bytes(test_file_, "old"));
    EXPECT_EQ(write_binary_file(test_file_, "new", false), ERR_COMM_SUCCESS);
    const std::string expected = "oldnew";
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>(expected.begin(), expected.end()));
}

TEST_F(TestFilesystemFile, WriteBinaryFileAppendCreatesFile)
{
    ASSERT_FALSE(is_file(test_file_));
    const std::string expected = "data";
    EXPECT_EQ(write_binary_file(test_file_, expected, false), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>(expected.begin(), expected.end()));
}

TEST_F(TestFilesystemFile, WriteBinaryFileEmptyContent)
{
    ASSERT_FALSE(is_file(test_file_));
    EXPECT_EQ(write_binary_file(test_file_, ""), ERR_COMM_SUCCESS);
    EXPECT_EQ(get_file_size(test_file_), 0);
    EXPECT_EQ(read_binary_file(test_file_), std::vector<uint8_t>{});
}

TEST_F(TestFilesystemFile, WriteBinaryFileTargetInvalid)
{
    EXPECT_EQ(write_binary_file(process_parent_, ""), ERR_UTILS_NOT_FILE);
}

TEST_F(TestFilesystemFile, WriteBinaryFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(write_binary_file(invalid, ""), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, WriteBinaryFileUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_写入二进制"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    const std::string expected = "data";
    ASSERT_EQ(write_binary_file(file, expected), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_binary_file(file), std::vector<uint8_t>(expected.begin(), expected.end()));
    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, WriteBinaryFileMissingParentFails)
{
    const std::string dir = join_paths({process_parent_, "missing_binary_dir"});
    ASSERT_FALSE(dir.empty());
    ASSERT_EQ(delete_directory(dir), ERR_COMM_SUCCESS);
    const std::string file = join_paths({dir, "file"});
    ASSERT_FALSE(file.empty());
    EXPECT_NE(write_binary_file(file, "data"), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_file(file));
}

TEST_F(TestFilesystemFile, CopyFileSuccess)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(test_file_), read_text_file(newFile));
    EXPECT_EQ(get_file_size(test_file_), get_file_size(newFile));

    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, CopyFileOverwriteSuccess)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(newFile), "");
    EXPECT_EQ(get_file_size(newFile), 0);

    std::string text = "12345";
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, newFile, true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), read_text_file(newFile));
    EXPECT_EQ(get_file_size(test_file_), get_file_size(newFile));
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, CopyFileSrcNonexistent)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    EXPECT_EQ(copy_file(test_file_, newFile), ERR_UTILS_NOT_FOUND);
}

TEST_F(TestFilesystemFile, CopyFileSrcInvalid)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    EXPECT_EQ(copy_file(process_parent_, newFile), ERR_UTILS_NOT_FILE);
}

TEST_F(TestFilesystemFile, CopyFileDstInvalid)
{
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_NE(copy_file(test_file_, process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, CopyFileSrcInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(copy_file(invalid, test_file_), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, CopyFileDstInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, invalid), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, CopyFileUnicodePath)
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

TEST_F(TestFilesystemFile, CopyFileDstAlreadyExists)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(test_file_, newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(newFile), "");
    EXPECT_EQ(get_file_size(newFile), 0);
    std::string text = "1234";
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);
    EXPECT_NE(copy_file(test_file_, newFile, false), ERR_COMM_SUCCESS);
    EXPECT_NE(read_text_file(test_file_), read_text_file(newFile));
    EXPECT_NE(get_file_size(test_file_), get_file_size(newFile));
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, RenameFileSuccess)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    EXPECT_EQ(rename_file(test_file_, newFile), ERR_COMM_SUCCESS);

    EXPECT_FALSE(is_file(test_file_));
    EXPECT_TRUE(is_file(newFile));

    EXPECT_EQ(read_text_file(newFile), text);
    EXPECT_EQ(get_file_size(newFile), text.size());

    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, RenameFileDestAlreadyExists)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(create_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_TRUE(is_file(test_file_));
    EXPECT_TRUE(is_file(newFile));

    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    EXPECT_NE(rename_file(test_file_, newFile), ERR_COMM_SUCCESS);

    EXPECT_TRUE(is_file(test_file_));

    EXPECT_EQ(read_text_file(newFile), "");
    EXPECT_EQ(get_file_size(newFile), 0);

    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, RenameFileOverwrite)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(create_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_TRUE(is_file(test_file_));
    EXPECT_TRUE(is_file(newFile));

    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    EXPECT_EQ(rename_file(test_file_, newFile, true), ERR_COMM_SUCCESS);

    EXPECT_FALSE(is_file(test_file_));
    EXPECT_TRUE(is_file(newFile));

    EXPECT_EQ(read_text_file(newFile), text);
    EXPECT_EQ(get_file_size(newFile), text.size());

    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, RenameFileSrcNonexistent)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";

    EXPECT_NE(rename_file(test_file_, newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, RenameFileSrcInvalid)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";

    EXPECT_NE(rename_file(process_parent_, newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, RenameFileSrcInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string newFile = process_parent_ + PATH_SEP + "file2";

    EXPECT_EQ(rename_file(invalid, newFile), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, RenameFileDestInvalid)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";

    EXPECT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    EXPECT_NE(rename_file(test_file_, process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, RenameFileDestInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));

    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_EQ(rename_file(test_file_, invalid), ERR_UTILS_PATH_UTF8_INVALID);
}

TEST_F(TestFilesystemFile, RenameFileUnicodePath)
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

TEST_F(TestFilesystemFile, GetFileModifyTimeUsesLastWrite)
{
    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(test_file_, "a"), ERR_COMM_SUCCESS);

    TimestampMs first = 0;
    ASSERT_EQ(get_file_modify_time(test_file_, first), ERR_COMM_SUCCESS);

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ASSERT_EQ(write_text_file(test_file_, "b", false), ERR_COMM_SUCCESS);

    TimestampMs second = 0;
    ASSERT_EQ(get_file_modify_time(test_file_, second), ERR_COMM_SUCCESS);

    EXPECT_GT(second, first);
}

TEST_F(TestFilesystemFile, ReadTextFileAcceptsNonTerminatedView)
{
    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(test_file_, "abc"), ERR_COMM_SUCCESS);

    std::string backed = test_file_ + "GARBAGE";
    std::string_view const path(backed.data(), test_file_.size());

    std::string content;
    ASSERT_EQ(read_text_file(path, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, "abc");
}

TEST_F(TestFilesystemFile, CreateAndDeleteFileUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_测试"});
    ASSERT_FALSE(file.empty());
    EXPECT_EQ(create_file(file), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_file(file));
    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_file(file));
}

}  // namespace utils_test::filesystem_test
