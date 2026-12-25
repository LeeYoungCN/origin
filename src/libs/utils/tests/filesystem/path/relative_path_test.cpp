/**
 * @file relative_path_test.cpp
 * @brief 公共入口相对路径回归测试。
 */
#include "gtest/gtest.h"

#include <memory>
#include <string>

#include "origin/common/error/error_codes.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "detail/filesystem_test_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class FilesystemRelativePathTest : public FilesystemTestBase {
protected:
    void SetUp() override
    {
        FilesystemTestBase::SetUp();
        test_dir_ = join_paths({process_parent_, "origin_relative_path_" + std::to_string(pid_)});
        ASSERT_FALSE(test_dir_.empty());
        ASSERT_EQ(delete_directory(test_dir_, true), ERR_COMM_SUCCESS);
        ASSERT_EQ(create_directory(test_dir_, true), ERR_COMM_SUCCESS);

        scoped_cwd_ = std::make_unique<ScopedCurrentDirectory>(test_dir_);
        ASSERT_TRUE(scoped_cwd_->changed());
    }

    void TearDown() override
    {
        scoped_cwd_.reset();
        EXPECT_EQ(delete_directory(test_dir_, true), ERR_COMM_SUCCESS);
        FilesystemTestBase::TearDown();
    }

protected:
    std::string test_dir_;
    std::unique_ptr<ScopedCurrentDirectory> scoped_cwd_;
};

TEST_F(FilesystemRelativePathTest, CreateAndQueryRelativeDirectory)
{
    ASSERT_EQ(create_directory("rel_dir", true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_directory("rel_dir"));
    EXPECT_EQ(get_entry_type("rel_dir"), EntryType::Directory);
    EXPECT_EQ(delete_directory("rel_dir", true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory("rel_dir"));
}

TEST_F(FilesystemRelativePathTest, FileLifecycleRelativePath)
{
    ASSERT_EQ(create_file("rel.txt"), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_file("rel.txt"));
    ASSERT_EQ(write_text_file("rel.txt", "hello", true), ERR_COMM_SUCCESS);

    std::string content;
    ASSERT_EQ(read_text_file("rel.txt", content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, "hello");

    FileSize size = 0;
    ASSERT_EQ(get_file_size("rel.txt", size), ERR_COMM_SUCCESS);
    EXPECT_EQ(size, 5u);

    FileInfo info{};
    ASSERT_EQ(get_file_info("rel.txt", info), ERR_COMM_SUCCESS);
    EXPECT_EQ(info.path, "rel.txt");
    EXPECT_EQ(info.type, EntryType::File);
    EXPECT_EQ(info.size, 5u);

    EXPECT_EQ(delete_file("rel.txt"), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_file("rel.txt"));
}

TEST_F(FilesystemRelativePathTest, CopyAndRenameRelativePath)
{
    ASSERT_EQ(write_text_file("src.txt", "data", true), ERR_COMM_SUCCESS);

    ASSERT_EQ(copy_file("src.txt", "copy.txt"), ERR_COMM_SUCCESS);
    EXPECT_TRUE(is_file("copy.txt"));

    ASSERT_EQ(rename_file("copy.txt", "renamed.txt"), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_file("copy.txt"));
    EXPECT_TRUE(is_file("renamed.txt"));

    std::string content;
    ASSERT_EQ(read_text_file("renamed.txt", content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, "data");

    EXPECT_EQ(delete_file("renamed.txt"), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file("src.txt"), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemRelativePathTest, DeleteDirectoryRelativePath)
{
    ASSERT_EQ(create_directory("sub", true), ERR_COMM_SUCCESS);
    ASSERT_EQ(create_file("sub/a.txt"), ERR_COMM_SUCCESS);

    EXPECT_EQ(delete_directory("sub", true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(is_directory("sub"));
}

TEST_F(FilesystemRelativePathTest, UnicodeRelativePath)
{
    const std::string file = "相对路径_文件.txt";
    const std::string text = "你好";
    ASSERT_EQ(write_text_file(file, text, true), ERR_COMM_SUCCESS);

    EXPECT_TRUE(is_file(file));
    EXPECT_EQ(get_entry_type(file), EntryType::File);

    std::string content;
    ASSERT_EQ(read_text_file(file, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, text);

    FileSize size = 0;
    ASSERT_EQ(get_file_size(file, size), ERR_COMM_SUCCESS);
    EXPECT_EQ(size, text.size());

    EXPECT_EQ(delete_file(file), ERR_COMM_SUCCESS);
}

}  // namespace utils_test::filesystem_test
