/**
 * @file file_writer_st_test.cpp
 * @brief file_writer_st_test 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

#include "origin/common/error/error_codes.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/file_writer.h"
#include "origin/filesystem/filesystem.h"
#include "origin/process/process.h"

namespace utils_test::file_writer_st_test {
using namespace origin::filesystem;
using namespace origin::process;

class FileWriterStTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;

protected:
    std::string filename_{"test_file"};
    std::string suffix_{".log"};
    std::string directory_;
    std::string test_file_;
    std::shared_ptr<FileWriter> file_writer_;
};

void FileWriterStTest::SetUp()
{
    std::string proc_dir;
    (void)get_executable_directory(proc_dir);
    directory_ = join_paths({proc_dir, "test_file_writer_" + std::to_string(get_curr_proc_id())});
    test_file_ = join_paths({directory_, filename_ + suffix_});
}

void FileWriterStTest::TearDown()
{
    if (file_writer_) {
        (void)file_writer_->close();
    }
    (void)delete_directory(directory_);
}

TEST_F(FileWriterStTest, FileNameEmpty)
{
    EXPECT_THROW(FileWriter(""), std::invalid_argument);
}

TEST_F(FileWriterStTest, FileNameProcess)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_EQ(file_writer_->filename(), filename_ + suffix_);
    EXPECT_EQ(file_writer_->filename_stem(), filename_);
    EXPECT_EQ(file_writer_->directory(), directory_);
}

TEST_F(FileWriterStTest, OpenSuccess)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_TRUE(is_file(test_file_));
}

TEST_F(FileWriterStTest, AppendSize)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_EQ(file_writer_->size(), 0);
    EXPECT_TRUE(is_file(test_file_));

    FileSize expect_size = 0;
    for (uint32_t i = 0; i < 1024; i++) {
        std::string line = "line" + std::to_string(i);
        expect_size += line.length();
        EXPECT_EQ(file_writer_->write(line), ERR_COMM_SUCCESS);
        EXPECT_EQ(file_writer_->size(), expect_size);
        EXPECT_GE(file_writer_->size(), get_file_size(test_file_));
    }
    EXPECT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), get_file_size(test_file_));
}

TEST_F(FileWriterStTest, AppendLineSize)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_EQ(file_writer_->size(), 0);
    EXPECT_TRUE(is_file(test_file_));

    FileSize expect_size = 0;
    for (uint32_t i = 0; i < 1024; i++) {
        std::string line = "line" + std::to_string(i);
        expect_size += line.length() + 1;
        EXPECT_EQ(file_writer_->write_line(line), ERR_COMM_SUCCESS);
        EXPECT_EQ(file_writer_->size(), expect_size);
        EXPECT_GE(file_writer_->size(), get_file_size(test_file_));
    }
    EXPECT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), get_file_size(test_file_));
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), get_file_size(test_file_));
}

TEST_F(FileWriterStTest, AppendLineWithInternalNewlineSize)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    ASSERT_EQ(file_writer_->write_line("a\nb"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), get_file_size(test_file_));
}

TEST_F(FileWriterStTest, AppendMode)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_EQ(file_writer_->size(), 0);
    EXPECT_TRUE(is_file(test_file_));

    FileSize expect_size = 0;
    for (uint32_t i = 0; i < 64; i++) {
        std::string line = "line" + std::to_string(i);
        expect_size += line.length() + 1;
        EXPECT_EQ(file_writer_->write_line(line), ERR_COMM_SUCCESS);
        EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
        EXPECT_EQ(file_writer_->reopen(false), ERR_COMM_SUCCESS);
        EXPECT_EQ(file_writer_->size(), expect_size);
        EXPECT_GE(file_writer_->size(), get_file_size(test_file_));
    }
    EXPECT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), get_file_size(test_file_));
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), get_file_size(test_file_));
}

TEST_F(FileWriterStTest, ConstructorReportsOpenFailure)
{
    ASSERT_EQ(create_directory(directory_, true), ERR_COMM_SUCCESS);
    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_THROW(FileWriter(test_file_ + "/child"), std::runtime_error);
}

TEST_F(FileWriterStTest, WriteAfterCloseReportsNotOpen)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);

    EXPECT_EQ(file_writer_->write("should fail"), ERR_FILESYS_FILE_NOT_OPEN);
    EXPECT_EQ(file_writer_->write_line("should fail"), ERR_FILESYS_FILE_NOT_OPEN);
    EXPECT_EQ(file_writer_->flush(), ERR_FILESYS_FILE_NOT_OPEN);
}

TEST_F(FileWriterStTest, ConstructorRejectsDirectoryPath)
{
    ASSERT_EQ(create_directory(directory_, true), ERR_COMM_SUCCESS);
    EXPECT_THROW(FileWriter{directory_}, std::runtime_error);
}

TEST_F(FileWriterStTest, ReopenOverwriteTruncatesFile)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    ASSERT_EQ(file_writer_->write("first"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    ASSERT_GT(file_writer_->size(), 0U);

    ASSERT_EQ(file_writer_->reopen(true), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), 0U);

    ASSERT_EQ(file_writer_->write("second"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), 6U);
    EXPECT_EQ(read_text_file(test_file_), "second");
}

TEST_F(FileWriterStTest, ReopenOpenFailureClosesStream)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    ASSERT_EQ(file_writer_->write("data"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);

    // 用同名目录占住文件路径，让 reopen 的 open_it 稳定失败。
    ASSERT_EQ(delete_file(test_file_), ERR_COMM_SUCCESS);
    ASSERT_EQ(create_directory(test_file_, true), ERR_COMM_SUCCESS);

    EXPECT_NE(file_writer_->reopen(false), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->write("x"), ERR_FILESYS_FILE_NOT_OPEN);
    EXPECT_EQ(file_writer_->write_line("x"), ERR_FILESYS_FILE_NOT_OPEN);
    EXPECT_EQ(file_writer_->flush(), ERR_FILESYS_FILE_NOT_OPEN);
    EXPECT_EQ(file_writer_->size(), 0U);
}

TEST_F(FileWriterStTest, RepeatedCloseReturnsSuccess)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    ASSERT_EQ(file_writer_->write("abc"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), 3U);
}

TEST_F(FileWriterStTest, WriteEmptyStringSucceeds)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    ASSERT_EQ(file_writer_->write(""), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), 0U);

    ASSERT_EQ(file_writer_->write("abc"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->write(""), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), 3U);

    ASSERT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(read_text_file(test_file_), "abc");
}

TEST_F(FileWriterStTest, UnicodePathOpenAndWrite)
{
    const std::string dir = join_paths({directory_, "目录_测试"});
    const std::string file = join_paths({dir, "文件_写入.log"});
    ASSERT_FALSE(file.empty());

    file_writer_ = std::make_shared<FileWriter>(file);
    ASSERT_TRUE(is_file(file));
    ASSERT_EQ(file_writer_->write("hello"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);

    ASSERT_EQ(file_writer_->reopen(false), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->write_line("world"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), 11U);
    EXPECT_EQ(read_text_file(file), "helloworld\n");
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
}

TEST_F(FileWriterStTest, InvalidUtf8PathThrowsInvalidArgument)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_THROW(FileWriter{invalid}, std::invalid_argument);
}

}  // namespace utils_test::file_writer_st_test
