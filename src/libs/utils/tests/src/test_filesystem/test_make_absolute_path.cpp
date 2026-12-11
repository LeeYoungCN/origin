/**
 * @file test_make_absolute_path.cpp
 * @brief make_absolute_path 路径转换测试。
 */
#include "gtest/gtest.h"

#include <string>

#include "origin/common/common_error_code.h"

#include "origin/filesystem/filesystem.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class TestMakeAbsolutePath : public TestFilesystemBase {};

TEST_F(TestMakeAbsolutePath, EmptyRelPathUsesCwd)
{
    const std::string rel_path;
    const std::string base_dir;
    const std::string expect = cwd_;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, EmptyRelPathUsesBase)
{
    const std::string rel_path;
    const std::string base_dir = join_paths({cwd_, "test.log"});
    const std::string& expect = base_dir;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, EmptyRelPathWithRelativeBase)
{
    const std::string rel_path;
    const std::string base_dir = "test";
    const std::string expect = join_paths({cwd_, base_dir});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, RelativeRelPathJoinedToBase)
{
    const std::string rel_path = "sub/a.txt";
    const std::string base_dir;
    const std::string expect = join_paths({cwd_, "sub", "a.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, RelativeBaseResolvedFromCwd)
{
    const std::string rel_path = "a.txt";
    const std::string base_dir = "sub";
    const std::string expect = join_paths({cwd_, base_dir, rel_path});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, AbsoluteRelPathIgnoresBase)
{
    const std::string rel_path = process_;
    const std::string base_dir = cwd_;
    const std::string expect = process_;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, DotSegmentsFolded)
{
    const std::string rel_path = "a/./b/../c.txt";
    const std::string base_dir;
    const std::string expect = join_paths({cwd_, "a", "c.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

}  // namespace utils_test::filesystem_test
