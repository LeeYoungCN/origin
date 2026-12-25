/**
 * @file directory_test.cpp
 * @brief 目录接口测试。
 */
#include "origin/common/error/error_codes.h"
#include "origin/common/macros/compiler.h"
#if !OS_WINDOWS
#include <sys/stat.h>
#include <unistd.h>

#include "origin/common/types/filesystem_types.h"
#endif

#include "gtest/gtest.h"

#include <string>

#include "origin/filesystem/filesystem.h"

#include "detail/filesystem_test_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class FilesystemDirectoryTest : public FilesystemTestBase {
protected:
    void SetUp() override;
    void TearDown() override;

protected:
    std::string test_dir1_;
    std::string test_dir2_;
};

void FilesystemDirectoryTest::SetUp()
{
    FilesystemTestBase::SetUp();

    EXPECT_EQ(
        make_absolute_path("./test_dir1_" + std::to_string(pid_), process_parent_, test_dir1_),
        ERR_COMM_SUCCESS);
    EXPECT_EQ(make_absolute_path("./test_dir2_" + std::to_string(pid_), test_dir1_, test_dir2_),
              ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_directory(test_dir1_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(test_dir1_));
}

void FilesystemDirectoryTest::TearDown()
{
    EXPECT_EQ(delete_directory(test_dir1_, true), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemDirectoryTest, IsDirectoryExistingDirectory)
{
    EXPECT_TRUE(is_directory(process_parent_));
}

TEST_F(FilesystemDirectoryTest, IsDirectoryMissingPath)
{
    EXPECT_FALSE(is_directory(test_dir1_));
}

TEST_F(FilesystemDirectoryTest, IsDirectoryNonDirectory)
{
    EXPECT_FALSE(is_directory(process_));
}

TEST_F(FilesystemDirectoryTest, IsDirectoryUnicodePath)
{
    const std::string dir = join_paths({test_dir1_, "目录_判断"});
    ASSERT_FALSE(dir.empty());
    EXPECT_FALSE(is_directory(dir));
    ASSERT_EQ(create_directory(dir, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_directory(dir));
    EXPECT_EQ(delete_directory(dir, true), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemDirectoryTest, IsDirectoryErrorCode)
{
    bool out = false;
    EXPECT_EQ(is_directory(process_parent_, out), ERR_COMM_SUCCESS);
    EXPECT_TRUE(out);

    out = true;
    EXPECT_EQ(is_directory(process_, out), ERR_COMM_SUCCESS);
    EXPECT_FALSE(out);

    out = true;
    EXPECT_EQ(is_directory(test_dir1_, out), ERR_COMM_SUCCESS);
    EXPECT_FALSE(out);

    out = true;
    EXPECT_EQ(is_directory(process_ + "/nonexistent", out), ERR_COMM_SUCCESS);
    EXPECT_FALSE(out);
}

TEST_F(FilesystemDirectoryTest, IsDirectoryEmptyPathReturnsParamEmpty)
{
    bool out = true;
    EXPECT_EQ(is_directory("", out), ERR_COMM_PARAM_EMPTY);
    EXPECT_TRUE(out);
    EXPECT_FALSE(is_directory(""));
}

TEST_F(FilesystemDirectoryTest, IsDirectoryInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    bool out = true;
    EXPECT_EQ(is_directory(invalid, out), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_TRUE(out);
}

TEST_F(FilesystemDirectoryTest, QueryErrorPropagates)
{
#if OS_WINDOWS
    GTEST_SKIP() << "Cannot trigger symlink_status failure on Windows without ACL changes";
#else
    if (geteuid() == 0) {
        GTEST_SKIP() << "root ignores directory permission bits";
    }
    const std::string dir = join_paths({cwd_, "origin_perm_dir_" + std::to_string(pid_)});
    (void)delete_directory(dir, true);
    ASSERT_EQ(create_directory(dir, true), ERR_COMM_SUCCESS);
    const std::string child = join_paths({dir, "child"});
    ASSERT_EQ(::chmod(dir.c_str(), 0), 0);

    bool out = true;
    EXPECT_EQ(is_directory(child, out), ERR_FILESYS_PERMISSION_DENIED);
    EXPECT_TRUE(out);
    EntryType type = EntryType::Socket;
    EXPECT_EQ(get_entry_type(child, type), ERR_FILESYS_PERMISSION_DENIED);
    EXPECT_EQ(type, EntryType::Socket);
    EXPECT_EQ(create_directory(child), ERR_FILESYS_PERMISSION_DENIED);
    EXPECT_EQ(delete_directory(child), ERR_FILESYS_PERMISSION_DENIED);

    ASSERT_EQ(::chmod(dir.c_str(), 0700), 0);
    EXPECT_EQ(delete_directory(dir, true), ERR_COMM_SUCCESS);
#endif
}

TEST_F(FilesystemDirectoryTest, CreateDirectoryExistingDirectory)
{
    EXPECT_EQ(create_directory(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemDirectoryTest, CreateDirectoryNonDirectory)
{
    EXPECT_EQ(create_directory(process_), ERR_FILESYS_NOT_DIRECTORY);
}

TEST_F(FilesystemDirectoryTest, CreateDirectoryNonRecursiveExistingParent)
{
    EXPECT_EQ(create_directory(test_dir1_, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(test_dir2_));
    EXPECT_EQ(create_directory(test_dir2_, false), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_directory(test_dir2_));
}

TEST_F(FilesystemDirectoryTest, CreateDirectoryNonRecursiveMissingParent)
{
    EXPECT_EQ(create_directory(test_dir2_, false), ERR_FILESYS_NOT_FOUND);
    EXPECT_FALSE(is_directory(test_dir2_));
}

TEST_F(FilesystemDirectoryTest, CreateDirectoryRecursiveCreatesParents)
{
    EXPECT_FALSE(is_directory(test_dir1_));
    EXPECT_EQ(create_directory(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_directory(test_dir2_));
}

TEST_F(FilesystemDirectoryTest, CreateDirectoryEmptyPathReturnsParamEmpty)
{
    EXPECT_EQ(create_directory(""), ERR_COMM_PARAM_EMPTY);
    EXPECT_EQ(create_directory("", false), ERR_COMM_PARAM_EMPTY);
}

TEST_F(FilesystemDirectoryTest, CreateDirectoryInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(create_directory(invalid), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_EQ(create_directory(invalid, false), ERR_FILESYS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemDirectoryTest, DeleteDirectoryMissingPath)
{
    EXPECT_EQ(delete_directory(test_dir1_), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemDirectoryTest, DeleteDirectoryPathUnderFile)
{
    EXPECT_EQ(delete_directory(process_ + "/nonexistent"), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemDirectoryTest, DeleteDirectoryNonDirectory)
{
    EXPECT_EQ(delete_directory(process_), ERR_FILESYS_NOT_DIRECTORY);
}

TEST_F(FilesystemDirectoryTest, DeleteDirectoryEmptyPathReturnsParamEmpty)
{
    EXPECT_EQ(delete_directory(""), ERR_COMM_PARAM_EMPTY);
    EXPECT_EQ(delete_directory("", false), ERR_COMM_PARAM_EMPTY);
}

TEST_F(FilesystemDirectoryTest, DeleteDirectoryInvalidUtf8ReturnsPathInvalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(delete_directory(invalid), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_EQ(delete_directory(invalid, false), ERR_FILESYS_PATH_UTF8_INVALID);
}

TEST_F(FilesystemDirectoryTest, DeleteDirectoryNonRecursiveNonEmptyFails)
{
    EXPECT_EQ(create_directory(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_directory(test_dir2_));

    EXPECT_EQ(delete_directory(test_dir1_, false), ERR_FILESYS_DIR_NOT_EMPTY);

    EXPECT_TRUE(is_directory(test_dir1_));
}

TEST_F(FilesystemDirectoryTest, DeleteDirectoryNonRecursiveEmptyDirectories)
{
    EXPECT_EQ(create_directory(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_directory(test_dir2_));

    EXPECT_EQ(delete_directory(test_dir2_, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(test_dir2_));

    EXPECT_EQ(delete_directory(test_dir1_, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(test_dir1_));
}

TEST_F(FilesystemDirectoryTest, DeleteDirectoryRecursiveNonEmptyDirectory)
{
    EXPECT_EQ(create_directory(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_directory(test_dir2_));

    EXPECT_EQ(delete_directory(test_dir2_, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(test_dir2_));
}

TEST_F(FilesystemDirectoryTest, CreateAndDeleteDirectoryUnicodePath)
{
    const std::string dir = join_paths({test_dir1_, "目录_测试"});
    ASSERT_FALSE(dir.empty());
    EXPECT_EQ(create_directory(dir, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_directory(dir));
    EXPECT_EQ(delete_directory(dir, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory(dir));
}

}  // namespace utils_test::filesystem_test
