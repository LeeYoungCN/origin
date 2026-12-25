/**
 * @file file_info_test.cpp
 * @brief 文件信息接口测试：is_file、get_file_size、get_file_modify_time。
 */
#include "origin/common/error/error_codes.h"
#include "origin/common/macros/compiler.h"

#if !OS_WINDOWS
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "gtest/gtest.h"

#include <chrono>
#include <string>
#include <thread>

#include "origin/common/types/date_time_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "detail/file_test_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class FilesystemFileInfoTest : public FilesystemFileTestBase {};

TEST_F(FilesystemFileInfoTest, IsFile)
{
    EXPECT_TRUE(is_file(process_));
}

TEST_F(FilesystemFileInfoTest, IsFileNonexistent)
{
    EXPECT_FALSE(is_file(test_file_));
}

TEST_F(FilesystemFileInfoTest, IsFileTypeInvalid)
{
    EXPECT_FALSE(is_file(process_parent_));
}

TEST_F(FilesystemFileInfoTest, IsFileErrorCode)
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

TEST_F(FilesystemFileInfoTest, IsFileUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_判断"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_file(file));
    ASSERT_EQ(write_text_file(file, "a"), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_file(file));
    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileInfoTest, IsFileInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    bool out = true;
    EXPECT_EQ(is_file(invalid, out), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_TRUE(out);
}

TEST_F(FilesystemFileInfoTest, QueryErrorPropagates)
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
    EXPECT_EQ(is_file(child, out), ERR_FILESYS_PERMISSION_DENIED);
    EXPECT_TRUE(out);

    FileSize size = 0;
    EXPECT_EQ(get_file_size(child, size), ERR_FILESYS_PERMISSION_DENIED);

    std::string content = "keep";
    EXPECT_EQ(read_text_file(child, content), ERR_FILESYS_PERMISSION_DENIED);
    EXPECT_EQ(content, "keep");

    ASSERT_EQ(::chmod(dir.c_str(), 0700), 0);
    EXPECT_EQ(delete_directory(dir, true), ERR_COMM_SUCCESS);
#endif
}

TEST_F(FilesystemFileInfoTest, GetFileSizeSuccess)
{
    const std::string text = "1234";
    ASSERT_FALSE(is_file(test_file_));
    ASSERT_EQ(write_text_file(test_file_, text), ERR_COMM_SUCCESS);

    FileSize size = 0;
    EXPECT_EQ(get_file_size(test_file_, size), ERR_COMM_SUCCESS);
    EXPECT_EQ(size, text.size());
}

TEST_F(FilesystemFileInfoTest, GetFileSizeMissing)
{
    ASSERT_FALSE(is_file(test_file_));

    FileSize size = 42;
    EXPECT_EQ(get_file_size(test_file_, size), ERR_FILESYS_NOT_FOUND);
    EXPECT_EQ(size, 42);
}

TEST_F(FilesystemFileInfoTest, GetFileSizeDirectory)
{
    FileSize size = 42;
    EXPECT_EQ(get_file_size(process_parent_, size), ERR_FILESYS_NOT_FILE);
    EXPECT_EQ(size, 42);
}

TEST_F(FilesystemFileInfoTest, GetFileSizeUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_大小"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(file, "hello", true), ERR_COMM_SUCCESS);

    FileSize size = 0;
    EXPECT_EQ(get_file_size(file, size), ERR_COMM_SUCCESS);
    EXPECT_EQ(size, 5u);
    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileInfoTest, GetFileSizeInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    FileSize size = 42;
    EXPECT_EQ(get_file_size(invalid, size), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_EQ(size, 42);
}

TEST_F(FilesystemFileInfoTest, GetFileModifyTimeUsesLastWrite)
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

TEST_F(FilesystemFileInfoTest, GetFileModifyTimeInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    TimestampMs time = 42;

    EXPECT_EQ(get_file_modify_time(invalid, time), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_EQ(time, 42);
}

TEST_F(FilesystemFileInfoTest, GetFileModifyTimeMissing)
{
    TimestampMs time = 42;

    EXPECT_EQ(get_file_modify_time(test_file_, time), ERR_FILESYS_NOT_FOUND);
    EXPECT_EQ(time, 42);
}

TEST_F(FilesystemFileInfoTest, GetFileModifyTimeDirectory)
{
    TimestampMs time = 42;

    EXPECT_EQ(get_file_modify_time(process_parent_, time), ERR_FILESYS_NOT_FILE);
    EXPECT_EQ(time, 42);
}

TEST_F(FilesystemFileInfoTest, GetFileModifyTimeUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_修改时间"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(file, "a"), ERR_COMM_SUCCESS);

    TimestampMs time = 0;
    EXPECT_EQ(get_file_modify_time(file, time), ERR_COMM_SUCCESS);
    EXPECT_GT(time, 0);

    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileInfoTest, GetFileModifyTimeValueOverloadFailure)
{
    const std::string invalid(1, static_cast<char>(0xFF));

    EXPECT_EQ(get_file_modify_time(invalid), 0);
}

TEST_F(FilesystemFileInfoTest, GetFileInfoSuccess)
{
    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(test_file_, "hello", true), ERR_COMM_SUCCESS);

    FileInfo info{};
    ASSERT_EQ(get_file_info(test_file_, info), ERR_COMM_SUCCESS);
    EXPECT_EQ(info.path, test_file_);
    EXPECT_EQ(info.type, EntryType::File);
    EXPECT_EQ(info.size, 5u);
    EXPECT_GT(info.modify_time, 0);
}

TEST_F(FilesystemFileInfoTest, GetFileInfoMissing)
{
    FileInfo info{};
    info.path = "keep";
    info.type = EntryType::Directory;
    info.size = 42;
    info.modify_time = 42;

    EXPECT_EQ(get_file_info(test_file_, info), ERR_FILESYS_NOT_FOUND);
    EXPECT_EQ(info.path, "keep");
    EXPECT_EQ(info.type, EntryType::Directory);
    EXPECT_EQ(info.size, 42u);
    EXPECT_EQ(info.modify_time, 42);
}

TEST_F(FilesystemFileInfoTest, GetFileInfoDirectory)
{
    FileInfo info{};
    info.path = "keep";

    EXPECT_EQ(get_file_info(process_parent_, info), ERR_FILESYS_NOT_FILE);
    EXPECT_EQ(info.path, "keep");
}

TEST_F(FilesystemFileInfoTest, GetFileInfoInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    FileInfo info{};
    info.path = "keep";

    EXPECT_EQ(get_file_info(invalid, info), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_EQ(info.path, "keep");
}

TEST_F(FilesystemFileInfoTest, GetFileInfoUnicodePath)
{
    const std::string file = join_paths({process_parent_, "文件_信息"});
    ASSERT_FALSE(file.empty());
    ASSERT_EQ(delete_file(file), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(file, "hello", true), ERR_COMM_SUCCESS);

    FileInfo info{};
    ASSERT_EQ(get_file_info(file, info), ERR_COMM_SUCCESS);
    EXPECT_EQ(info.path, file);
    EXPECT_EQ(info.type, EntryType::File);
    EXPECT_EQ(info.size, 5u);
    EXPECT_GT(info.modify_time, 0);

    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemFileInfoTest, GetFileInfoValueOverloadFailure)
{
    const std::string invalid(1, static_cast<char>(0xFF));

    const FileInfo info = get_file_info(invalid);
    EXPECT_TRUE(info.path.empty());
    EXPECT_EQ(info.type, EntryType::Nonexistent);
    EXPECT_EQ(info.size, 0u);
    EXPECT_EQ(info.modify_time, 0);
}

}  // namespace utils_test::filesystem_test
