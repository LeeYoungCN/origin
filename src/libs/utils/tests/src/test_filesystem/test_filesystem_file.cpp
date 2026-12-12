/**
 * @file test_filesystem_file.cpp
 * @brief 文件系统文件操作测试。
 */
#include "gtest/gtest.h"

#include <chrono>
#include <string>
#include <thread>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/macros/compiler.h"
#include "origin/common/types/date_time_types.h"

#include "origin/filesystem/filesystem.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class TestFilesystemFile : public TestFilesystemBase {
protected:
    void SetUp() override;
    void TearDown() override;

protected:
    std::string m_testFile;
    std::string m_testFilename{"test_file"};
};

void TestFilesystemFile::SetUp()
{
    TestFilesystemBase::SetUp();
    EXPECT_EQ(make_absolute_path(m_testFilename, process_parent_, m_testFile), ERR_COMM_SUCCESS);
}

void TestFilesystemFile::TearDown()
{
    TestFilesystemBase::TearDown();
    EXPECT_EQ(delete_file(m_testFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, file_exists)
{
    EXPECT_TRUE(file_exists(process_));
}

TEST_F(TestFilesystemFile, file_exists_nonexistent)
{
    EXPECT_FALSE(file_exists(m_testFile));
}

TEST_F(TestFilesystemFile, file_exists_type_invalid)
{
    EXPECT_FALSE(file_exists(process_parent_));
}

TEST_F(TestFilesystemFile, create_file_already_exists)
{
    EXPECT_EQ(create_file(process_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, create_file_type_invalid)
{
    EXPECT_NE(create_file(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, create_file_success)
{
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, create_file_dir_nonexistent)
{
    std::string newFile;
    EXPECT_EQ(make_absolute_path(m_testFilename, process_parent_ + "/nonexistent", newFile),
              ERR_COMM_SUCCESS);
    EXPECT_NE(create_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, delete_file_dir_nonexistent)
{
    std::string newFile;
    EXPECT_EQ(make_absolute_path(m_testFilename, process_parent_ + "/nonexistent", newFile),
              ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, delete_file_type_invalid)
{
    EXPECT_NE(delete_file(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, delete_file_file_exist)
{
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_file(m_testFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, read_file_success)
{
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(m_testFile), "");
    EXPECT_EQ(get_file_size(m_testFile), 0);
}

TEST_F(TestFilesystemFile, read_file_target_invalid)
{
    EXPECT_EQ(read_text_file(process_parent_), "");
}

TEST_F(TestFilesystemFile, read_file_nonexistent)
{
    EXPECT_EQ(read_text_file(m_testFile), "");
}

TEST_F(TestFilesystemFile, write_text_file_success)
{
    std::string text = "1234";
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(m_testFile, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(m_testFile), text);
    EXPECT_EQ(get_file_size(m_testFile), text.size());
}

TEST_F(TestFilesystemFile, write_text_file_overwrite_success)
{
    std::string text = "1234";
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(write_text_file(m_testFile, text, true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(m_testFile), text);
    EXPECT_EQ(get_file_size(m_testFile), text.size());

    EXPECT_EQ(write_text_file(m_testFile, text, true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(m_testFile), text);
    EXPECT_EQ(get_file_size(m_testFile), text.size());
}

TEST_F(TestFilesystemFile, write_text_file_append_success)
{
    std::string text = "1234\n";
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(write_text_file(m_testFile, text, false), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(m_testFile), text);
#if OS_WINDOWS
    EXPECT_EQ(get_file_size(m_testFile), text.length() + 1);
#else
    EXPECT_EQ(get_file_size(m_testFile), text.length());
#endif

    EXPECT_EQ(write_text_file(m_testFile, text, false), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(m_testFile), text + text);
#if OS_WINDOWS
    EXPECT_EQ(get_file_size(m_testFile), 2 * (text.length() + 1));
#else
    EXPECT_EQ(get_file_size(m_testFile), 2 * (text.length()));
#endif
}

TEST_F(TestFilesystemFile, write_text_file_nonexistent)
{
    EXPECT_NE(write_text_file(m_testFile, ""), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, write_text_file_target_invalid)
{
    EXPECT_NE(write_text_file(process_parent_, ""), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, copy_file_success)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";

    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(m_testFile, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(m_testFile, newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(m_testFile), read_text_file(newFile));
    EXPECT_EQ(get_file_size(m_testFile), get_file_size(newFile));

    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, copy_file_over_write_success)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(m_testFile, newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(newFile), "");
    EXPECT_EQ(get_file_size(newFile), 0);

    std::string text = "12345";
    EXPECT_EQ(write_text_file(m_testFile, text), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(m_testFile, newFile, true), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(m_testFile), read_text_file(newFile));
    EXPECT_EQ(get_file_size(m_testFile), get_file_size(newFile));
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, copy_file_src_nonexistent)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    EXPECT_NE(copy_file(m_testFile, newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, copy_file_src_invalid)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    EXPECT_NE(copy_file(process_parent_, newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, copy_file_dst_invalid)
{
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_NE(copy_file(m_testFile, process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, copy_file_dst_already_exist)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(copy_file(m_testFile, newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(read_text_file(newFile), "");
    EXPECT_EQ(get_file_size(newFile), 0);
    std::string text = "1234";
    EXPECT_EQ(write_text_file(m_testFile, text), ERR_COMM_SUCCESS);
    EXPECT_NE(copy_file(m_testFile, newFile, false), ERR_COMM_SUCCESS);
    EXPECT_NE(read_text_file(m_testFile), read_text_file(newFile));
    EXPECT_NE(get_file_size(m_testFile), get_file_size(newFile));
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, rename_file_success)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(m_testFile, text), ERR_COMM_SUCCESS);

    EXPECT_EQ(rename_file(m_testFile, newFile), ERR_COMM_SUCCESS);

    EXPECT_FALSE(file_exists(m_testFile));
    EXPECT_TRUE(file_exists(newFile));

    EXPECT_EQ(read_text_file(newFile), text);
    EXPECT_EQ(get_file_size(newFile), text.size());

    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, rename_file_dest_already_exist)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(create_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_TRUE(file_exists(m_testFile));
    EXPECT_TRUE(file_exists(newFile));

    EXPECT_EQ(write_text_file(m_testFile, text), ERR_COMM_SUCCESS);

    EXPECT_NE(rename_file(m_testFile, newFile), ERR_COMM_SUCCESS);

    EXPECT_TRUE(file_exists(m_testFile));

    EXPECT_EQ(read_text_file(newFile), "");
    EXPECT_EQ(get_file_size(newFile), 0);

    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, rename_file_overwrite)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";
    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(create_file(newFile), ERR_COMM_SUCCESS);

    EXPECT_TRUE(file_exists(m_testFile));
    EXPECT_TRUE(file_exists(newFile));

    EXPECT_EQ(write_text_file(m_testFile, text), ERR_COMM_SUCCESS);

    EXPECT_EQ(rename_file(m_testFile, newFile, true), ERR_COMM_SUCCESS);

    EXPECT_FALSE(file_exists(m_testFile));
    EXPECT_TRUE(file_exists(newFile));

    EXPECT_EQ(read_text_file(newFile), text);
    EXPECT_EQ(get_file_size(newFile), text.size());

    EXPECT_EQ(delete_file(newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, rename_file_src_nonexistent)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";

    EXPECT_NE(rename_file(m_testFile, newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, rename_file_src_invalid)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";

    EXPECT_NE(rename_file(process_parent_, newFile), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, rename_file_dest_invalid)
{
    std::string newFile = process_parent_ + PATH_SEP + "file2";
    std::string text = "12345";

    EXPECT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_EQ(write_text_file(m_testFile, text), ERR_COMM_SUCCESS);

    EXPECT_NE(rename_file(m_testFile, process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemFile, get_file_modify_time_uses_last_write)
{
    ASSERT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(m_testFile, "a"), ERR_COMM_SUCCESS);

    TimestampMs first = 0;
    ASSERT_EQ(get_file_modify_time(m_testFile, first), ERR_COMM_SUCCESS);

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ASSERT_EQ(write_text_file(m_testFile, "b", false), ERR_COMM_SUCCESS);

    TimestampMs second = 0;
    ASSERT_EQ(get_file_modify_time(m_testFile, second), ERR_COMM_SUCCESS);

    EXPECT_GT(second, first);
}

TEST_F(TestFilesystemFile, read_text_file_accepts_non_terminated_view)
{
    ASSERT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    ASSERT_EQ(write_text_file(m_testFile, "abc"), ERR_COMM_SUCCESS);

    std::string backed = m_testFile + "GARBAGE";
    std::string_view const path(backed.data(), m_testFile.size());

    std::string content;
    ASSERT_EQ(read_text_file(path, content), ERR_COMM_SUCCESS);
    EXPECT_EQ(content, "abc");
}

}  // namespace utils_test::filesystem_test
