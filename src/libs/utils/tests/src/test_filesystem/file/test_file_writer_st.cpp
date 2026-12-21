/**
 * @file test_file_writer_st.cpp
 * @brief test_file_writer_st 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

#include "origin/common/common_error_code.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/file_writer.h"
#include "origin/filesystem/filesystem.h"
#include "origin/process/process.h"
#include "origin/utils/utils_error_code.h"

#include "test_base.h"

namespace utils_test::file_writer_st_test {
using namespace origin::filesystem;
using namespace origin::process;

class TestFileWriterSt : public ::testing::Test {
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

void TestFileWriterSt::SetUp()
{
    std::string proc_dir;
    (void)get_executable_directory(proc_dir);
    directory_ = join_paths({proc_dir, "test_file_writer_" + std::to_string(get_curr_proc_id())});
    test_file_ = join_paths({directory_, filename_ + suffix_});
}

void TestFileWriterSt::TearDown()
{
    if (file_writer_) {
        (void)file_writer_->close();
    }
    (void)delete_directory(directory_);
}

TEST_F(TestFileWriterSt, file_name_empty)
{
    EXPECT_THROW(FileWriter(""), std::invalid_argument);
}

TEST_F(TestFileWriterSt, file_name_process)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_EQ(file_writer_->filename(), filename_ + suffix_);
    EXPECT_EQ(file_writer_->filename_stem(), filename_);
    EXPECT_EQ(file_writer_->directory(), directory_);
}

TEST_F(TestFileWriterSt, open_success)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_TRUE(is_file(test_file_));
}

TEST_F(TestFileWriterSt, append_size)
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
        EXPECT_GE(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
    }
    EXPECT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
}

TEST_F(TestFileWriterSt, append_line_size)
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
        EXPECT_GE(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
    }
    EXPECT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
}

TEST_F(TestFileWriterSt, append_line_with_internal_newline_size)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    ASSERT_EQ(file_writer_->write_line("a\nb"), ERR_COMM_SUCCESS);
    ASSERT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
}

TEST_F(TestFileWriterSt, append_mode)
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
        EXPECT_GE(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
    }
    EXPECT_EQ(file_writer_->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(file_writer_->size(), utils_test::filesystem_test::get_file_size(test_file_));
}

TEST_F(TestFileWriterSt, constructor_reports_open_failure)
{
    ASSERT_EQ(create_directory(directory_, true), ERR_COMM_SUCCESS);
    ASSERT_EQ(create_file(test_file_), ERR_COMM_SUCCESS);
    EXPECT_THROW(FileWriter(test_file_ + "/child"), std::runtime_error);
}

TEST_F(TestFileWriterSt, write_after_close_reports_not_open)
{
    file_writer_ = std::make_shared<FileWriter>(test_file_);
    EXPECT_EQ(file_writer_->close(), ERR_COMM_SUCCESS);

    EXPECT_EQ(file_writer_->write("should fail"), ERR_UTILS_FILE_NOT_OPEN);
    EXPECT_EQ(file_writer_->flush(), ERR_UTILS_FILE_NOT_OPEN);
}

TEST_F(TestFileWriterSt, unicode_path_open_and_write)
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

TEST_F(TestFileWriterSt, invalid_utf8_path_throws_invalid_argument)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_THROW(FileWriter{invalid}, std::invalid_argument);
}

}  // namespace utils_test::file_writer_st_test
