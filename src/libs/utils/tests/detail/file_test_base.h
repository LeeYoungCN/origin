/**
 * @file file_test_base.h
 * @brief 文件接口测试夹具与写入辅助。
 */
#pragma once

#include "gtest/gtest.h"

#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <string_view>

#include "origin/common/error/error_codes.h"

#include "origin/filesystem/filesystem.h"

#include "detail/filesystem_test_base.h"

namespace utils_test::filesystem_test {

class FilesystemFileTestBase : public FilesystemTestBase {
protected:
    void SetUp() override
    {
        FilesystemTestBase::SetUp();
        EXPECT_EQ(
            origin::filesystem::make_absolute_path(test_filename_, process_parent_, test_file_),
            ERR_COMM_SUCCESS);
    }

    void TearDown() override
    {
        FilesystemTestBase::TearDown();
        EXPECT_EQ(origin::filesystem::delete_file(test_file_), ERR_COMM_SUCCESS);
    }

protected:
    std::string test_file_;
    std::string test_filename_{"test_file"};
};

// 测试写入也用 UTF-8 路径，避免 Windows 下 std::ofstream(std::string) 按 ACP 解释。
inline std::filesystem::path to_filesystem_path(const std::string& utf8_path)
{
    const auto* data = reinterpret_cast<const char8_t*>(utf8_path.data());
    return std::u8string(data, utf8_path.size());
}

inline bool write_file_bytes(const std::string& utf8_path, std::string_view content)
{
    std::ofstream file(to_filesystem_path(utf8_path), std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    file.write(content.data(), static_cast<std::streamsize>(content.size()));
    file.close();
    return !file.fail();
}

}  // namespace utils_test::filesystem_test
