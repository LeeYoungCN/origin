/**
 * @file main.cpp
 * @brief 测试入口。
 */
#include "gtest/gtest.h"

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/macros/compiler.h"
#include "origin/common/version.h"

#include "origin/filesystem/filesystem.h"

#include "detail/common.hpp"

#if OS_WINDOWS
// SDK 窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <consoleapi.h>
#include <consoleapi2.h>
#include <minwindef.h>
#include <winnls.h>
namespace {
// 控制台代码页属于整个终端窗口且进程退出后不会自动恢复；这里同时设置输入和输出代码页，
// 退出时还原，避免测试进程把同一窗口后续的 configure/build 留在 UTF-8 状态。
class ConsoleCodePageGuard {
public:
    ConsoleCodePageGuard() : original_input_(GetConsoleCP()), original_output_(GetConsoleOutputCP())
    {
        SetConsoleCP(CP_UTF8);
        SetConsoleOutputCP(CP_UTF8);
    }
    ~ConsoleCodePageGuard()
    {
        if (original_input_ != 0) {
            SetConsoleCP(original_input_);
        }
        if (original_output_ != 0) {
            SetConsoleOutputCP(original_output_);
        }
    }
    ConsoleCodePageGuard(const ConsoleCodePageGuard&) = delete;
    ConsoleCodePageGuard& operator=(const ConsoleCodePageGuard&) = delete;

private:
    UINT original_input_;
    UINT original_output_;
};
}  // namespace
#endif

int main(int argc, char* argv[])
{
#if OS_WINDOWS
    ConsoleCodePageGuard console_code_page_guard;
#endif
    auto dir = logging_test::get_log_dir();

    origin::debug::DebugLogger::instance().set_level(origin::debug::Level::Info);
    ORIGIN_DEBUG_INFO("Running main() from \"{}\".", __FILE__);
    ORIGIN_DEBUG_INFO("Log file directory: \"{}\".", dir);
    ORIGIN_DEBUG_INFO("Origin {}", origin::version());
    if (!origin::headers_match_binary()) {
        ORIGIN_DEBUG_ERROR("Header/binary version mismatch: headers={} binary={}",
                         origin::compiled_version().string,
                         origin::version());
    }

    testing::InitGoogleTest(&argc, argv);
    auto rst = RUN_ALL_TESTS();
    ORIGIN_DEBUG_INFO("Run all tests finish. Result: {}.", rst);
    (void)origin::filesystem::delete_directory(dir);

    return rst;
}
