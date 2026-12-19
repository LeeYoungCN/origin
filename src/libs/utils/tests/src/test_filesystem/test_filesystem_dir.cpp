/**
 * @file test_filesystem_dir.cpp
 * @brief test_filesystem_dir 测试。
 */
#include "gtest/gtest.h"

#include <string>

#include "origin/common/common_error_code.h"
#include "origin/common/macros/compiler.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {
using namespace origin::filesystem;

class TestFilesystemDir : public TestFilesystemBase {
protected:
    void SetUp() override;
    void TearDown() override;

protected:
    std::string m_testDir1;
    std::string m_testDir2;
};

void TestFilesystemDir::SetUp()
{
    TestFilesystemBase::SetUp();

    EXPECT_EQ(
        make_absolute_path("./test_dir1_" + std::to_string(pid_), process_parent_, m_testDir1),
        ERR_COMM_SUCCESS);
    EXPECT_EQ(make_absolute_path("./test_dir2_" + std::to_string(pid_), m_testDir1, m_testDir2),
              ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_dir(m_testDir1, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(m_testDir1));
}

void TestFilesystemDir::TearDown()
{
    EXPECT_EQ(delete_dir(m_testDir1, true), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemDir, DirExists_Exist)
{
    EXPECT_TRUE(dir_exists(process_parent_));
}

TEST_F(TestFilesystemDir, DirExists_NonExist)
{
    EXPECT_FALSE(dir_exists(m_testDir1));
}

TEST_F(TestFilesystemDir, DirExists_TargetInvalid)
{
    EXPECT_FALSE(dir_exists(process_));
}

TEST_F(TestFilesystemDir, DeleteDir_NotExist)
{
    EXPECT_EQ(delete_dir(m_testDir1), ERR_COMM_SUCCESS);
    EXPECT_EQ(delete_dir(process_ + "/nonexistent"), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemDir, DeleteDir_TypeInvalid)
{
    EXPECT_NE(delete_dir(process_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemDir, CreateDir_TypeInvalid)
{
    EXPECT_NE(create_dir(process_), ERR_COMM_SUCCESS);
}

#if OS_WINDOWS
TEST_F(TestFilesystemDir, InvalidUtf8PathReturnsUtf8Invalid)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(create_dir(invalid), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(create_dir(invalid, false), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(delete_dir(invalid), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(delete_dir(invalid, false), ERR_UTILS_PATH_UTF8_INVALID);
}
#endif

TEST_F(TestFilesystemDir, CreateDelete_UnicodePath)
{
    const std::string dir = join_paths({m_testDir1, "目录_测试"});
    ASSERT_FALSE(dir.empty());
    EXPECT_EQ(create_dir(dir, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(dir));
    EXPECT_EQ(delete_dir(dir, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(dir));
}

TEST_F(TestFilesystemDir, CreateDir_AlreadyExist)
{
    EXPECT_EQ(create_dir(process_parent_), ERR_COMM_SUCCESS);
}

TEST_F(TestFilesystemDir, CreateDir_NotRecursiveSuccess)
{
    EXPECT_EQ(create_dir(m_testDir1, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(m_testDir2));
    EXPECT_EQ(create_dir(m_testDir2, false), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(m_testDir2));
}

TEST_F(TestFilesystemDir, CreateDir_NotRecursiveFalse)
{
    EXPECT_NE(create_dir(m_testDir2, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(m_testDir2));
}

TEST_F(TestFilesystemDir, CreateDir_RecursiveSuccess)
{
    EXPECT_FALSE(dir_exists(m_testDir1));
    EXPECT_EQ(create_dir(m_testDir2, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(m_testDir2));
}

TEST_F(TestFilesystemDir, DeleteDir_NotRecursiveFalse)
{
    EXPECT_EQ(create_dir(m_testDir2, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(m_testDir2));

    EXPECT_NE(delete_dir(m_testDir1, false), ERR_COMM_SUCCESS);
#if COMPILER_MINGW
#else
#endif
    EXPECT_TRUE(dir_exists(m_testDir1));
}

TEST_F(TestFilesystemDir, DeleteDir_NotRecursiveSuccess)
{
    EXPECT_EQ(create_dir(m_testDir2, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(m_testDir2));

    EXPECT_EQ(delete_dir(m_testDir2, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(m_testDir2));

    EXPECT_EQ(delete_dir(m_testDir1, false), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(m_testDir1));
}

TEST_F(TestFilesystemDir, DeleteDir_RecursiveSuccess)
{
    EXPECT_EQ(create_dir(m_testDir2, true), ERR_COMM_SUCCESS);
    EXPECT_TRUE(dir_exists(m_testDir2));

    EXPECT_EQ(delete_dir(m_testDir2, true), ERR_COMM_SUCCESS);
    EXPECT_FALSE(dir_exists(m_testDir2));
}

}  // namespace utils_test::filesystem_test
