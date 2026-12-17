/**
 * @file test_filesystem_filename.cpp
 * @brief 文件名解析测试：get_filename、get_stem、get_extension。
 */
#include "gtest/gtest.h"

#include <string>

#include "origin/common/common_error_code.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "test_filesystem_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class TestFilesystemFilename : public TestFilesystemBase {};

TEST_F(TestFilesystemFilename, GetFilenameBasic)
{
    std::string out = "sentinel";
    EXPECT_EQ(get_filename("a/b/c.txt", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "c.txt");

    EXPECT_EQ(get_filename("a/b/", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_filename("", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_filename("a/b/c.txt"), "c.txt");
    EXPECT_EQ(get_filename(""), "");
}

TEST_F(TestFilesystemFilename, GetFilenameInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string out = "sentinel";
    EXPECT_EQ(get_filename(invalid, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, "sentinel");
    EXPECT_EQ(get_filename(invalid), "");
}

TEST_F(TestFilesystemFilename, GetFilenameMatchesStemAndExtension)
{
    const std::string file_with_ext = get_stem(process_) + get_extension(process_);
    EXPECT_EQ(get_filename(process_), file_with_ext);
}

TEST_F(TestFilesystemFilename, GetStemBasic)
{
    std::string out = "sentinel";
    EXPECT_EQ(get_stem("archive.tar.gz", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "archive.tar");

    EXPECT_EQ(get_stem(".gitignore", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, ".gitignore");

    EXPECT_EQ(get_stem("a/b/", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_stem("", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_stem("archive.tar.gz"), "archive.tar");
    EXPECT_EQ(get_stem(""), "");
}

TEST_F(TestFilesystemFilename, GetStemInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string out = "sentinel";
    EXPECT_EQ(get_stem(invalid, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, "sentinel");
    EXPECT_EQ(get_stem(invalid), "");
}

TEST_F(TestFilesystemFilename, GetExtensionBasic)
{
    std::string out = "sentinel";
    EXPECT_EQ(get_extension("a/b/c.txt", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, ".txt");

    EXPECT_EQ(get_extension("archive.tar.gz", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, ".gz");

    EXPECT_EQ(get_extension(".gitignore", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_extension("a/b/", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_extension("", out), ERR_COMM_SUCCESS);
    EXPECT_EQ(out, "");

    EXPECT_EQ(get_extension("a/b/c.txt"), ".txt");
    EXPECT_EQ(get_extension("archive.tar.gz"), ".gz");
    EXPECT_EQ(get_extension(""), "");
}

TEST_F(TestFilesystemFilename, GetExtensionInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    std::string out = "sentinel";
    EXPECT_EQ(get_extension(invalid, out), ERR_UTILS_PATH_UTF8_INVALID);
    EXPECT_EQ(out, "sentinel");
    EXPECT_EQ(get_extension(invalid), "");
}

}  // namespace utils_test::filesystem_test
