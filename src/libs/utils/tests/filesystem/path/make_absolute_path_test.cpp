/**
 * @file make_absolute_path_test.cpp
 * @brief make_absolute_path 路径转换测试。
 */
#include "gtest/gtest.h"

#include <array>
#include <string>
#include <utility>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/macros/compiler.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "detail/filesystem_test_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class MakeAbsolutePathTest : public FilesystemTestBase {};

// relPath、baseDir 都为空，直接返回当前工作目录。
TEST_F(MakeAbsolutePathTest, EmptyRelPathUsesCwd)
{
    const std::string rel_path;
    const std::string base_dir;
    const std::string expect = cwd_;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// relPath 为空但给了 baseDir，返回 baseDir 的绝对形式。
TEST_F(MakeAbsolutePathTest, EmptyRelPathUsesBase)
{
    const std::string rel_path;
    const std::string base_dir = join_paths({cwd_, "test.log"});
    const std::string& expect = base_dir;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// relPath 为空、baseDir 是相对路径，先把 baseDir 按当前工作目录解析。
TEST_F(MakeAbsolutePathTest, EmptyRelPathWithRelativeBase)
{
    const std::string rel_path;
    const std::string base_dir = "test";
    const std::string expect = join_paths({cwd_, base_dir});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// 相对 relPath 拼到 baseDir；baseDir 为空时用当前工作目录。
TEST_F(MakeAbsolutePathTest, RelativeRelPathJoinedToBase)
{
    const std::string rel_path = "sub/a.txt";
    const std::string base_dir;
    const std::string expect = join_paths({cwd_, "sub", "a.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// 相对 baseDir 先解析成绝对路径，再和 relPath 拼接。
TEST_F(MakeAbsolutePathTest, RelativeBaseResolvedFromCwd)
{
    const std::string rel_path = "a.txt";
    const std::string base_dir = "sub";
    const std::string expect = join_paths({cwd_, base_dir, rel_path});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// 绝对 relPath 原样返回，baseDir 被忽略。
TEST_F(MakeAbsolutePathTest, AbsoluteRelPathIgnoresBase)
{
    const std::string rel_path = process_;
    const std::string base_dir = cwd_;
    const std::string expect = process_;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// 路径里的 . 和 .. 按词法折叠。
TEST_F(MakeAbsolutePathTest, DotSegmentsFolded)
{
    const std::string rel_path = "a/./b/../c.txt";
    const std::string base_dir;
    const std::string expect = join_paths({cwd_, "a", "c.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// 以 .. 开头的相对路径从 baseDir 往上跳。
TEST_F(MakeAbsolutePathTest, DotDotSegmentsFolded)
{
    const std::string rel_path = "../a.txt";
    const std::string base_dir = join_paths({cwd_, "sub"});
    const std::string expect = join_paths({cwd_, "a.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// 中文路径绝对化后保持 UTF-8。
TEST_F(MakeAbsolutePathTest, ChinesePathKeepsUtf8)
{
    const std::string rel_path = "中文/目录/文件.txt";
    const std::string base_dir = join_paths({cwd_, "中文基"});
    const std::string expect = join_paths({cwd_, "中文基", "中文", "目录", "文件.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// 4 字节 UTF-8（emoji）路径绝对化后保持原字节。
TEST_F(MakeAbsolutePathTest, EmojiPathKeepsUtf8)
{
    const std::string rel_path = "\xF0\x9F\x98\x80";
    const std::string base_dir;
    const std::string expect = join_paths({cwd_, rel_path});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// U+10FFFF 边界码点路径保持原字节。
TEST_F(MakeAbsolutePathTest, MaxCodePointPathKeepsUtf8)
{
    const std::string rel_path = "\xF4\x8F\xBF\xBF";
    const std::string base_dir;
    const std::string expect = join_paths({cwd_, rel_path});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// relPath 不是合法 UTF-8 时返回错误，out 保持不变。
TEST_F(MakeAbsolutePathTest, OutUnchangedWhenRelPathInvalidUtf8)
{
    const std::string rel_path(1, static_cast<char>(0xFF));
    const std::string base_dir;
    const std::string expect = "sentinel";
    std::string out = expect;
    EXPECT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, expect);

    EXPECT_EQ(make_absolute_path(rel_path, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), "");
}

// baseDir 不是合法 UTF-8 时返回错误，out 保持不变。
TEST_F(MakeAbsolutePathTest, OutUnchangedWhenBaseDirInvalidUtf8)
{
    const std::string rel_path = "a.txt";
    const std::string base_dir(1, static_cast<char>(0xFF));
    const std::string expect = "sentinel";
    std::string out = expect;
    EXPECT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), "");
}

// relPath 末尾的分隔符会保留在结果里。
TEST_F(MakeAbsolutePathTest, TrailingSeparatorInRelPathPreserved)
{
    const std::string rel_path = std::string("sub") + kPathSep;
    const std::string base_dir = cwd_;
    const std::string expect = join_paths({cwd_, "sub"}) + kPathSep;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// baseDir 末尾的分隔符不影响拼接结果。
TEST_F(MakeAbsolutePathTest, TrailingSeparatorInBaseDirIgnored)
{
    const std::string rel_path = "a.txt";
    const std::string base_dir = join_paths({cwd_, "sub"}) + kPathSep;
    const std::string expect = join_paths({cwd_, "sub", "a.txt"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// overlong、代理区、截断、越界等非法 UTF-8 都会被拒绝，out 保持不变。
TEST_F(MakeAbsolutePathTest, InvalidUtf8VariantsRejected)
{
    const std::array<std::pair<const char*, std::string>, 4> cases = {{
        {"overlong", std::string("\xC0\x80", 2)},
        {"surrogate", std::string("\xED\xA0\x80", 3)},
        {"truncated", std::string("\xE4\xB8", 2)},
        {"out_of_range", std::string("\xF4\x90\x80\x80", 4)},
    }};

    const std::string expect = "sentinel";

    for (const auto& [name, rel_path] : cases) {
        SCOPED_TRACE(name);
        std::string out = expect;
        EXPECT_EQ(make_absolute_path(rel_path, out), ERR_UTILS_PATH_UTF8_INVALID);
        EXPECT_EQ(out, expect);
        EXPECT_EQ(absolute_path(rel_path), "");
    }
}

#if OS_WINDOWS
// Windows 下，盘根相对路径按当前盘根解析。
TEST_F(MakeAbsolutePathTest, RootRelativePathUsesCurrentDriveRoot)
{
    const std::string rel_path = "\\foo";
    const std::string base_dir = cwd_;
    const std::string drive_root = cwd_.substr(0, 2) + "\\";
    const std::string expect = join_paths({drive_root, "foo"});
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// Windows 下，盘符相对路径按该盘当前目录解析。
TEST_F(MakeAbsolutePathTest, DriveRelativePathUsesDriveCwd)
{
    const std::string rel_path = "C:foo";
    const std::string base_dir = cwd_;
    const bool cwd_on_c = cwd_.size() >= 2 && (cwd_[0] == 'C' || cwd_[0] == 'c') && cwd_[1] == ':';
    const std::string expect = cwd_on_c ? join_paths({cwd_, "foo"}) : std::string("C:\\foo");
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// Windows 下，其他盘的绝对路径忽略 baseDir。
TEST_F(MakeAbsolutePathTest, AbsoluteRelPathFromOtherDriveIgnoresBase)
{
    const std::string rel_path = "D:\\data\\x.txt";
    const std::string base_dir = cwd_;
    const std::string& expect = rel_path;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    ASSERT_EQ(make_absolute_path(rel_path, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path), expect);
}

// Windows 下，反斜杠 UNC 路径原样返回。
TEST_F(MakeAbsolutePathTest, UncAbsolutePathIgnoresBase)
{
    const std::string rel_path = R"(\\server\share\dir\x.txt)";
    const std::string base_dir = cwd_;
    const std::string& expect = rel_path;
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}

// Windows 下，正斜杠 UNC 路径按 Win32 规则规范为反斜杠，并忽略 baseDir。
TEST_F(MakeAbsolutePathTest, ForwardSlashUncAbsolutePathIgnoresBase)
{
    const std::string rel_path = "//server/share/dir/x.txt";
    const std::string base_dir = cwd_;
    const std::string expect = R"(\\server\share\dir\x.txt)";
    std::string out;
    ASSERT_EQ(make_absolute_path(rel_path, base_dir, out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, expect);
    EXPECT_EQ(absolute_path(rel_path, base_dir), expect);
}
#endif

}  // namespace utils_test::filesystem_test
