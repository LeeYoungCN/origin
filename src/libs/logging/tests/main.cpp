/**
 * @file main.cpp
 * @brief 测试入口。
 */
#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// SDK 窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <consoleapi2.h>
#include <winnls.h>
#endif

#include "gtest/gtest.h"

#include "origin/common/debug/debug_logger.h"
#include "origin/common/version.h"

#include "origin/filesystem/filesystem.h"

#include "detail/common.hpp"

int main(int argc, char* argv[])
{
#if OS_WINDOWS
    SetConsoleOutputCP(CP_UTF8);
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
