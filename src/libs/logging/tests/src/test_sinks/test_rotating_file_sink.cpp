/**
 * @file test_rotating_file_sink.cpp
 * @brief test_rotating_file_sink 测试。
 */
#include "gtest/gtest.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"

#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/sinks/rotating_file_sink.hpp"

#include "detail/common.hpp"

using namespace origin::logging;
using namespace origin::filesystem;
using namespace origin::date_time;

namespace logging_test {
class TestRotatingFileSink : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override;
    void TearDown() override;

    std::string log_content_ = std::string(100, 'a');
    size_t log_msg_size_ = log_content_.size() + 1;

    static void init_log_file_list(std::vector<std::uint32_t>& exist_file_idx,
                                   uint32_t start_idx,
                                   uint32_t exist_file_count);
    static void append_log_file_list(std::vector<std::uint32_t>& exist_file_idx,
                                     uint32_t append_count);
    void create_log_files(const std::vector<std::uint32_t>& exist_file_idx,
                          uint32_t sleep_interval_ms = 5);

    void insert_log_msg(RotatingFileSink& sink,
                        uint32_t max_file_size,
                        uint32_t rotate_count) const;
    void test_rotate(const testing::TestInfo* test_info,
                     uint32_t start_idx,
                     uint32_t exist_file_count,
                     uint32_t rotate_count);
    void test_rotate_and_delete(const testing::TestInfo* test_info,
                                uint32_t max_files,
                                uint32_t start_idx,
                                uint32_t exist_file_count,
                                uint32_t rotate_count);
    std::string calc_log_file(const std::string& str);
    std::string calc_log_file(uint32_t idx);

    std::string dir_ = get_log_dir();
    std::string file_name_stem_;
    std::string extension_ = ".log";
};

void TestRotatingFileSink::SetUp()
{
    (void)delete_directory(dir_);
    EXPECT_FALSE(is_directory(dir_));
}

void TestRotatingFileSink::TearDown()
{
    (void)delete_directory(dir_);
    EXPECT_FALSE(is_directory(dir_));
}

std::string TestRotatingFileSink::calc_log_file(const std::string& str)
{
    return join_paths({dir_, file_name_stem_ + "." + str + extension_});
}

std::string TestRotatingFileSink::calc_log_file(uint32_t idx)
{
    return calc_log_file(std::to_string(idx));
}

void TestRotatingFileSink::init_log_file_list(std::vector<std::uint32_t>& exist_file_idx,
                                              const uint32_t start_idx,
                                              const uint32_t exist_file_count)
{
    for (uint32_t i = 0; i < exist_file_count; ++i) {
        uint32_t next_idx = start_idx + i;
        if (next_idx > RotatingFileSink::kMaxIndex) {
            next_idx -= RotatingFileSink::kMaxIndex;
        }
        exist_file_idx.push_back(next_idx);
    }
}

void TestRotatingFileSink::append_log_file_list(std::vector<std::uint32_t>& exist_file_idx,
                                                const uint32_t append_count)
{
    for (uint32_t i = 0; i < append_count; ++i) {
        uint32_t next_idx = (exist_file_idx.empty() ? 0 : exist_file_idx.back()) + 1;
        if (next_idx > RotatingFileSink::kMaxIndex) {
            next_idx -= RotatingFileSink::kMaxIndex;
        }
        exist_file_idx.push_back(next_idx);
    }
}

void TestRotatingFileSink::create_log_files(const std::vector<std::uint32_t>& exist_file_idx,
                                            const uint32_t sleep_interval_ms)
{
    for (const auto& idx : exist_file_idx) {
        std::string file = calc_log_file(idx);
        (void)create_file(file);
        sleep_ms(sleep_interval_ms);  // 确保文件修改时间不同
    }
}

void TestRotatingFileSink::insert_log_msg(RotatingFileSink& sink,
                                          uint32_t max_file_size,
                                          const uint32_t rotate_count) const
{
    sink.set_pattern("%v");

    size_t curr_size = 0;
    while (curr_size < rotate_count * max_file_size) {
        LogMsg const log_msg =
            create_log_msg(LOG_SRC_LOCAL, "noname", LogLevel::Error, log_content_);
        sink.log(log_msg);
        curr_size += log_msg_size_;
    }
}

void TestRotatingFileSink::test_rotate(const testing::TestInfo* test_info,
                                       uint32_t start_idx,
                                       const uint32_t exist_file_count,
                                       const uint32_t rotate_count)
{
    (void)create_directory(dir_);
    EXPECT_TRUE(is_directory(dir_));
    file_name_stem_ = get_logger_name(test_info);
    const std::string log_file = join_paths({dir_, file_name_stem_ + extension_});
    std::vector<uint32_t> exist_file_idx;

    init_log_file_list(exist_file_idx, start_idx, exist_file_count);

    create_log_files(exist_file_idx, 10);

    constexpr uint32_t kMaxFileSize = 1024;
    RotatingFileSink sink(log_file, kMaxFileSize, RotatingFileSink::kDefaultMaxFiles, false);

    insert_log_msg(sink, kMaxFileSize, rotate_count);
    append_log_file_list(exist_file_idx, rotate_count);

    EXPECT_TRUE(is_file(log_file));
    EXPECT_LT(get_file_size(log_file), kMaxFileSize);

    const uint32_t total_file_count = exist_file_count + rotate_count;
    ASSERT_TRUE(sink.get_file_list().size() == total_file_count);

    for (uint32_t i = exist_file_count; i < total_file_count; i++) {
        const uint32_t next_idx = exist_file_idx[i];

        std::string const next_log_file = calc_log_file(next_idx);

        EXPECT_TRUE(is_file(next_log_file)) << next_log_file;
        if (i >= exist_file_count) {
            EXPECT_LT(get_file_size(next_log_file), kMaxFileSize);
            EXPECT_GT(get_file_size(next_log_file), kMaxFileSize - log_msg_size_);
        }
    }
}

void TestRotatingFileSink::test_rotate_and_delete(const testing::TestInfo* test_info,
                                                  const uint32_t max_files,
                                                  const uint32_t start_idx,
                                                  const uint32_t exist_file_count,
                                                  const uint32_t rotate_count)
{
    (void)create_directory(dir_);
    EXPECT_TRUE(is_directory(dir_));
    file_name_stem_ = get_logger_name(test_info);
    const std::string log_file = join_paths({dir_, file_name_stem_ + extension_});
    constexpr uint32_t kMaxFileSize = 1024;

    std::vector<uint32_t> exist_file_idx;

    init_log_file_list(exist_file_idx, start_idx, exist_file_count);

    create_log_files(exist_file_idx, 10);

    RotatingFileSink sink(log_file, kMaxFileSize, max_files, false);

    insert_log_msg(sink, kMaxFileSize, rotate_count);

    append_log_file_list(exist_file_idx, rotate_count);

    ASSERT_TRUE(sink.get_file_list().size() <= max_files);

    for (uint32_t i = 0; i < exist_file_idx.size(); ++i) {
        const uint32_t idx = exist_file_idx[i];
        std::string const file = calc_log_file(idx);
        if (i < exist_file_idx.size() - max_files) {
            EXPECT_FALSE(is_file(file)) << file;
        } else {
            EXPECT_TRUE(is_file(file)) << file;
            EXPECT_LT(get_file_size(file), kMaxFileSize);
            EXPECT_GT(get_file_size(file), kMaxFileSize - log_msg_size_);
        }
    }
}

TEST_F(TestRotatingFileSink, invalid_param)
{
    std::string const log_file = join_paths({dir_, get_logger_name(test_info_) + extension_});
    EXPECT_THROW(RotatingFileSink(""), std::invalid_argument);
    EXPECT_THROW(RotatingFileSink(log_file, 0, RotatingFileSink::kDefaultMaxFiles),
                 std::invalid_argument);
    EXPECT_THROW(
        RotatingFileSink(
            log_file, RotatingFileSink::kDefaultMaxFileSize, RotatingFileSink::kMaxIndex + 1),
        std::out_of_range);
}

TEST_F(TestRotatingFileSink, init_with_existing_files)
{
    (void)create_directory(dir_);
    EXPECT_TRUE(is_directory(dir_));
    file_name_stem_ = get_logger_name(test_info_);
    const std::string log_file = join_paths({dir_, file_name_stem_ + extension_});

    // valid file
    std::vector<std::uint32_t> valid_file_idx;

    for (uint32_t i = RotatingFileSink::kMinIndex; i <= 100; ++i) {
        valid_file_idx.emplace_back(i);
    }

    constexpr uint32_t kStartIdx = 200;
    constexpr uint32_t kStep = 200;
    for (uint32_t i = kStartIdx; i <= RotatingFileSink::kMaxIndex; i += kStep) {
        valid_file_idx.emplace_back(i);
    }

    create_log_files(valid_file_idx);

    // invalid file
    (void)create_file(log_file);
    (void)create_file(calc_log_file("0"));
    (void)create_file(calc_log_file("00"));
    (void)create_file(calc_log_file("01"));
    (void)create_file(calc_log_file(""));
    (void)create_file(calc_log_file("a"));
    (void)create_file(calc_log_file(RotatingFileSink::kMaxIndex + 1));

    const RotatingFileSink sink(log_file,
                                RotatingFileSink::kDefaultMaxFileSize,
                                static_cast<uint32_t>(valid_file_idx.size()),
                                false);

    const auto file_list = sink.get_file_list();
    EXPECT_EQ(file_list.size(), valid_file_idx.size());

    for (uint32_t i = 0; i < valid_file_idx.size(); ++i) {
        std::string const file = calc_log_file(valid_file_idx[i]);
        EXPECT_EQ(file_list[i], file);
    }
}

TEST_F(TestRotatingFileSink, set_and_get_max_file_size)
{
    const std::string log_file = join_paths({dir_, get_logger_name(test_info_) + extension_});
    const RotatingFileSink sink(log_file, false);

    constexpr uint32_t kMaxFileSize = 1024;
    sink.set_max_file_size(kMaxFileSize);
    EXPECT_EQ(sink.max_file_size(), kMaxFileSize);

    sink.set_max_file_size(0);
    EXPECT_EQ(sink.max_file_size(), kMaxFileSize);
}

TEST_F(TestRotatingFileSink, set_and_get_max_files)
{
    const std::string log_file = join_paths({dir_, get_logger_name(test_info_) + extension_});
    const RotatingFileSink sink(log_file, false);

    constexpr uint32_t kMaxFiles = 5;
    sink.set_max_files(kMaxFiles);
    EXPECT_EQ(sink.max_files(), kMaxFiles);

    sink.set_max_files(RotatingFileSink::kMaxFiles + 1);
    EXPECT_EQ(sink.max_files(), kMaxFiles);
}

TEST_F(TestRotatingFileSink, rotate_with_no_existing_files)
{
    test_rotate(test_info_, 0, 0, 3);
}

TEST_F(TestRotatingFileSink, rotate_with_existing_files)
{
    constexpr uint32_t kStartIdx = RotatingFileSink::kMaxIndex - 3;
    constexpr uint32_t kFileCount = 8;
    constexpr uint32_t kRotateCount = 5;

    test_rotate(test_info_, kStartIdx, kFileCount, kRotateCount);
}

TEST_F(TestRotatingFileSink, rotate_with_existing_files_wrap_around)
{
    constexpr uint32_t kStartIdx = RotatingFileSink::kMaxIndex - 1;
    constexpr uint32_t kFileCount = 8;
    constexpr uint32_t kRotateCount = 6;

    test_rotate(test_info_, kStartIdx, kFileCount, kRotateCount);
}

TEST_F(TestRotatingFileSink, rotate_with_existing_files_wrap_around_large)
{
    constexpr uint32_t kStartIdx = RotatingFileSink::kMaxIndex - 5;
    constexpr uint32_t kFileCount = 3;
    constexpr uint32_t kRotateCount = 10;

    test_rotate(test_info_, kStartIdx, kFileCount, kRotateCount);
}

TEST_F(TestRotatingFileSink, rotate_and_delete_with_no_existing_files)
{
    constexpr uint32_t kMaxFiles = 3;
    constexpr uint32_t kRotateCnt = 5;

    constexpr uint32_t kStartIdx = RotatingFileSink::kMinIndex;
    constexpr uint32_t kExistFileCount = 0;

    test_rotate_and_delete(test_info_, kMaxFiles, kStartIdx, kExistFileCount, kRotateCnt);
}

TEST_F(TestRotatingFileSink, rotate_and_delete_with_existing_files)
{
    constexpr uint32_t kMaxFiles = 3;
    constexpr uint32_t kRotateCnt = 5;

    constexpr uint32_t kStartIdx = RotatingFileSink::kMinIndex;
    constexpr uint32_t kExistFileCount = 3;

    test_rotate_and_delete(test_info_, kMaxFiles, kStartIdx, kExistFileCount, kRotateCnt);
}

TEST_F(TestRotatingFileSink, rotate_and_delete_with_existing_files_wrap_around)
{
    constexpr uint32_t kMaxFiles = 5;
    constexpr uint32_t kRotateCnt = 10;

    constexpr uint32_t kStartIdx = RotatingFileSink::kMaxIndex - 1;
    constexpr uint32_t kExistFileCount = 3;

    test_rotate_and_delete(test_info_, kMaxFiles, kStartIdx, kExistFileCount, kRotateCnt);
}

TEST_F(TestRotatingFileSink, rotate_and_delete_with_existing_files_wrap_around_large)
{
    constexpr uint32_t kMaxFiles = 5;
    constexpr uint32_t kRotateCnt = 10;

    constexpr uint32_t kStartIdx = RotatingFileSink::kMaxIndex - 3;
    constexpr uint32_t kExistFileCount = 3;

    test_rotate_and_delete(test_info_, kMaxFiles, kStartIdx, kExistFileCount, kRotateCnt);
}

TEST_F(TestRotatingFileSink, rotate_and_delete_with_zero_max_files)
{
    constexpr uint32_t kMaxFiles = 0;
    constexpr uint32_t kRotateCnt = 10;

    constexpr uint32_t kStartIdx = RotatingFileSink::kMinIndex;
    constexpr uint32_t kExistFileCount = 3;

    test_rotate_and_delete(test_info_, kMaxFiles, kStartIdx, kExistFileCount, kRotateCnt);
}
}  // namespace logging_test
