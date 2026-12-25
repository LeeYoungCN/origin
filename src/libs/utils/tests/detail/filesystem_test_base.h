/**
 * @file filesystem_test_base.h
 * @brief 文件系统测试夹具。
 */
#pragma once

#include "gtest/gtest.h"

#include <filesystem>
#include <string>
#include <system_error>

#include "origin/common/types/process_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/process/process.h"

namespace utils_test::filesystem_test {

// 测试写入与切换目录也用 UTF-8 路径，避免 Windows 下 std::filesystem(std::string) 按 ACP 解释。
inline std::filesystem::path to_filesystem_path(const std::string& utf8_path)
{
    const auto* data = reinterpret_cast<const char8_t*>(utf8_path.data());
    return std::u8string(data, utf8_path.size());
}

// 进入指定目录并在作用域结束时恢复原工作目录，用于相对路径测试。
class ScopedCurrentDirectory {
public:
    explicit ScopedCurrentDirectory(const std::string& utf8_dir)
    {
        std::error_code ec;
        previous_ = std::filesystem::current_path(ec);
        previous_ok_ = !ec;
        std::filesystem::current_path(to_filesystem_path(utf8_dir), ec);
        changed_ = !ec;
    }

    ~ScopedCurrentDirectory()
    {
        if (!previous_ok_) {
            return;
        }
        std::error_code ec;
        std::filesystem::current_path(previous_, ec);
    }

    ScopedCurrentDirectory(const ScopedCurrentDirectory&) = delete;
    ScopedCurrentDirectory& operator=(const ScopedCurrentDirectory&) = delete;

    [[nodiscard]] bool changed() const { return changed_; }

private:
    std::filesystem::path previous_;
    bool previous_ok_ = false;
    bool changed_ = false;
};

class FilesystemTestBase : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override
    {
        process_ = origin::process::get_executable_path();
        process_parent_ = origin::filesystem::get_parent_path(process_);
        cwd_ = origin::filesystem::get_current_working_directory();
        pid_ = origin::process::get_curr_proc_id();
    };
    void TearDown() override {};

protected:
    std::string process_;
    std::string process_parent_;
    std::string cwd_;
    ProcessId pid_ = 0;
};

}  // namespace utils_test::filesystem_test
