/**
 * @file test_make_absolute_path.cpp
 * @brief make_absolute_path 路径转换测试。
 */
#include "gtest/gtest.h"

#include <string>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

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

TEST_F(TestMakeAbsolutePath, DotDotSegmentsFolded)
{
    const std::string rel_path = "../a.txt";
    const std::string base_dir = join_paths({cwd_, "sub"});
    const std::string expect = join_paths({cwd_, "a.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, ChinesePathKeepsUtf8)
{
    const std::string rel_path = "中文/目录/文件.txt";
    const std::string base_dir = join_paths({cwd_, "中文基"});
    const std::string expect = join_paths({cwd_, "中文基", "中文", "目录", "文件.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

#ifdef OS_WINDOWS
TEST_F(TestMakeAbsolutePath, OutUnchangedWhenRelPathInvalidUtf8)
{
    const std::string rel_path(1, static_cast<char>(0xFF));
    const std::string base_dir;
    const std::string expect = "sentinel";
    std::string out = "sentinel";
    EXPECT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, expect);

    EXPECT_EQ(make_absolute_path(rel_path, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, OutUnchangedWhenBaseDirInvalidUtf8)
{
    const std::string rel_path = "a.txt";
    const std::string base_dir(1, static_cast<char>(0xFF));
    const std::string expect = "sentinel";
    std::string out = "sentinel";
    EXPECT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, RootRelativePathUsesCurrentDriveRoot)
{
    const std::string rel_path = "\\foo";
    const std::string drive_root = cwd_.substr(0, 2) + "\\";
    const std::string expect = join_paths({drive_root, "foo"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, DriveRelativePathUsesDriveCwd)
{
    const std::string rel_path = "C:foo";
    const bool cwd_on_c = cwd_.size() >= 2 && (cwd_[0] == 'C' || cwd_[0] == 'c') && cwd_[1] == ':';
    const std::string expect = cwd_on_c ? join_paths({cwd_, "foo"}) : std::string("C:\\foo");
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, AbsoluteRelPathFromOtherDriveIgnoresBase)
{
    const std::string rel_path = "D:\\data\\x.txt";
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, rel_path);
}

TEST_F(TestMakeAbsolutePath, UncAbsolutePathIgnoresBase)
{
    const std::string rel_path = R"(\\server\share\dir\x.txt)";
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, cwd_, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, rel_path);
}
#endif

TEST_F(TestMakeAbsolutePath, TrailingSeparatorInRelPathPreserved)
{
    const std::string rel_path = std::string("sub") + PATH_SEP;
    const std::string base_dir = cwd_;
    const std::string expect = join_paths({cwd_, "sub"}) + PATH_SEP;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

TEST_F(TestMakeAbsolutePath, TrailingSeparatorInBaseDirIgnored)
{
    const std::string rel_path = "a.txt";
    const std::string base_dir = join_paths({cwd_, "sub"}) + PATH_SEP;
    const std::string expect = join_paths({cwd_, "sub", "a.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
}

}  // namespace utils_test::filesystem_test
