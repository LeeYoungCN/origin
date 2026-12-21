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
    std::string m_filename{"test_file"};
    std::string m_suffix{".log"};
    std::string m_directory;
    std::string m_testFile;
    std::shared_ptr<FileWriter> m_fileWriter;
};

void TestFileWriterSt::SetUp()
{
    std::string procDir;
    (void)get_executable_directory(procDir);
    m_directory = join_paths({procDir, "test_file_writer_" + std::to_string(get_curr_proc_id())});
    m_testFile = join_paths({m_directory, m_filename + m_suffix});
}

void TestFileWriterSt::TearDown()
{
    if (m_fileWriter) {
        (void)m_fileWriter->close();
    }
    (void)delete_directory(m_directory);
}

TEST_F(TestFileWriterSt, file_name_empty)
{
    EXPECT_THROW(FileWriter(""), std::invalid_argument);
}

TEST_F(TestFileWriterSt, file_name_process)
{
    m_fileWriter = std::make_shared<FileWriter>(m_testFile);
    EXPECT_EQ(m_fileWriter->filename(), m_filename + m_suffix);
    EXPECT_EQ(m_fileWriter->filename_stem(), m_filename);
    EXPECT_EQ(m_fileWriter->directory(), m_directory);
}

TEST_F(TestFileWriterSt, open_success)
{
    m_fileWriter = std::make_shared<FileWriter>(m_testFile);
    EXPECT_TRUE(is_file(m_testFile));
}

TEST_F(TestFileWriterSt, append_size)
{
    m_fileWriter = std::make_shared<FileWriter>(m_testFile);
    EXPECT_EQ(m_fileWriter->size(), 0);
    EXPECT_TRUE(is_file(m_testFile));

    FileSize expectSize = 0;
    for (uint32_t i = 0; i < 1024; i++) {
        std::string line = "line" + std::to_string(i);
        expectSize += line.length();
        EXPECT_EQ(m_fileWriter->write(line), ERR_COMM_SUCCESS);
        EXPECT_EQ(m_fileWriter->size(), expectSize);
        EXPECT_GE(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
    }
    EXPECT_EQ(m_fileWriter->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(m_fileWriter->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
}

TEST_F(TestFileWriterSt, append_line_size)
{
    m_fileWriter = std::make_shared<FileWriter>(m_testFile);
    EXPECT_EQ(m_fileWriter->size(), 0);
    EXPECT_TRUE(is_file(m_testFile));

    FileSize expectSize = 0;
    for (uint32_t i = 0; i < 1024; i++) {
        std::string line = "line" + std::to_string(i);
        expectSize += line.length() + 1;
        EXPECT_EQ(m_fileWriter->write_line(line), ERR_COMM_SUCCESS);
        EXPECT_EQ(m_fileWriter->size(), expectSize);
        EXPECT_GE(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
    }
    EXPECT_EQ(m_fileWriter->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
    EXPECT_EQ(m_fileWriter->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
}

TEST_F(TestFileWriterSt, append_line_with_internal_newline_size)
{
    m_fileWriter = std::make_shared<FileWriter>(m_testFile);
    ASSERT_EQ(m_fileWriter->write_line("a\nb"), ERR_COMM_SUCCESS);
    ASSERT_EQ(m_fileWriter->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
}

TEST_F(TestFileWriterSt, append_mode)
{
    m_fileWriter = std::make_shared<FileWriter>(m_testFile);
    EXPECT_EQ(m_fileWriter->size(), 0);
    EXPECT_TRUE(is_file(m_testFile));

    FileSize expectSize = 0;
    for (uint32_t i = 0; i < 64; i++) {
        std::string line = "line" + std::to_string(i);
        expectSize += line.length() + 1;
        EXPECT_EQ(m_fileWriter->write_line(line), ERR_COMM_SUCCESS);
        EXPECT_EQ(m_fileWriter->close(), ERR_COMM_SUCCESS);
        EXPECT_EQ(m_fileWriter->reopen(false), ERR_COMM_SUCCESS);
        EXPECT_EQ(m_fileWriter->size(), expectSize);
        EXPECT_GE(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
    }
    EXPECT_EQ(m_fileWriter->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
    EXPECT_EQ(m_fileWriter->close(), ERR_COMM_SUCCESS);
    EXPECT_EQ(m_fileWriter->size(), utils_test::filesystem_test::get_file_size(m_testFile));
}

TEST_F(TestFileWriterSt, constructor_reports_open_failure)
{
    ASSERT_EQ(create_directory(m_directory, true), ERR_COMM_SUCCESS);
    ASSERT_EQ(create_file(m_testFile), ERR_COMM_SUCCESS);
    EXPECT_THROW(FileWriter(m_testFile + "/child"), std::runtime_error);
}

TEST_F(TestFileWriterSt, write_after_close_reports_not_open)
{
    m_fileWriter = std::make_shared<FileWriter>(m_testFile);
    EXPECT_EQ(m_fileWriter->close(), ERR_COMM_SUCCESS);

    EXPECT_EQ(m_fileWriter->write("should fail"), ERR_UTILS_FILE_NOT_OPEN);
    EXPECT_EQ(m_fileWriter->flush(), ERR_UTILS_FILE_NOT_OPEN);
}

TEST_F(TestFileWriterSt, unicode_path_open_and_write)
{
    const std::string dir = join_paths({m_directory, "目录_测试"});
    const std::string file = join_paths({dir, "文件_写入.log"});
    ASSERT_FALSE(file.empty());

    m_fileWriter = std::make_shared<FileWriter>(file);
    ASSERT_TRUE(is_file(file));
    ASSERT_EQ(m_fileWriter->write("hello"), ERR_COMM_SUCCESS);
    ASSERT_EQ(m_fileWriter->flush(), ERR_COMM_SUCCESS);

    ASSERT_EQ(m_fileWriter->reopen(false), ERR_COMM_SUCCESS);
    ASSERT_EQ(m_fileWriter->write_line("world"), ERR_COMM_SUCCESS);
    ASSERT_EQ(m_fileWriter->flush(), ERR_COMM_SUCCESS);
    EXPECT_EQ(m_fileWriter->size(), 11U);
    EXPECT_EQ(read_text_file(file), "helloworld\n");
    EXPECT_EQ(m_fileWriter->close(), ERR_COMM_SUCCESS);
}

TEST_F(TestFileWriterSt, invalid_utf8_path_throws_invalid_argument)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_THROW(FileWriter{invalid}, std::invalid_argument);
}

}  // namespace utils_test::file_writer_st_test
