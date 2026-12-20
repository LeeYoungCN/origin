/**
 * @file main.cpp
 * @brief 测试入口。
 */
#include "gtest/gtest.h"

#include "origin/common/debug/debug_logger.h"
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
// 控制台代码页属于整个终端窗口且进程退出后不会自动恢复；这里只改输出代码页，
// 退出时还原，避免测试进程把同一窗口后续的 configure/build 留在 UTF-8 状态。
class ConsoleOutputCodePageGuard {
public:
    ConsoleOutputCodePageGuard() : original_(GetConsoleOutputCP()) { SetConsoleOutputCP(CP_UTF8); }
    ~ConsoleOutputCodePageGuard()
    {
        if (original_ != 0) {
            SetConsoleOutputCP(original_);
        }
    }
    ConsoleOutputCodePageGuard(const ConsoleOutputCodePageGuard&) = delete;
    ConsoleOutputCodePageGuard& operator=(const ConsoleOutputCodePageGuard&) = delete;

private:
    UINT original_;
};
}  // namespace
#endif

int main(int argc, char* argv[])
{
#if OS_WINDOWS
    ConsoleOutputCodePageGuard console_output_guard;
#endif
    auto dir = logging_test::get_log_dir();

    origin_set_debug_logger_level(ORG_DBG_LVL_INFO);
    ORIGIN_DEBUG_INFO("Running main() from \"{}\".", __FILE__);
    ORIGIN_DEBUG_INFO("Log file directory: \"{}\".", dir);
    ORIGIN_DEBUG_INFO("Origin {}", origin::version());
    if (!origin::headers_match_binary()) {
        ORIGIN_DEBUG_ERR("Header/binary version mismatch: headers={} binary={}",
                         origin::compiled_version().string,
                         origin::version());
    }

    testing::InitGoogleTest(&argc, argv);
    auto rst = RUN_ALL_TESTS();
    ORIGIN_DEBUG_INFO("Run all tests finish. Result: {}.", rst);
    (void)origin::filesystem::delete_directory(dir);

    return rst;
}
