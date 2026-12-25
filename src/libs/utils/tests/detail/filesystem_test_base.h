/**
 * @file filesystem_test_base.h
 * @brief 文件系统测试夹具。
 */
#pragma once

#include "gtest/gtest.h"

#include <string>

#include "origin/common/types/process_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/process/process.h"

namespace utils_test::filesystem_test {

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
