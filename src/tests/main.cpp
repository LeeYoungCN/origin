
#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
#include <windows.h>

#include <consoleapi2.h>
#include <winnls.h>
#endif

#include "gtest/gtest.h"

#include "origin/common/debug/debug_logger.h"
#include "origin/common/version.h"

int main(int argc, char* argv[])
{
#if OS_WINDOWS
    SetConsoleOutputCP(CP_UTF8);
#endif
    origin_set_debug_logger_level(ORG_DBG_LVL_INFO);
    ORIGIN_DEBUG_INFO("Running main() from {}", __FILE__);
    ORIGIN_DEBUG_INFO("Origin {}", origin::version());
    if (!origin::headers_match_binary()) {
        ORIGIN_DEBUG_ERR("Header/binary version mismatch: headers={} binary={}",
                         origin::compiled_version().string,
                         origin::version());
    }
    testing::InitGoogleTest(&argc, argv);
    auto rst = RUN_ALL_TESTS();

    ORIGIN_DEBUG_INFO("Run all tests finish. Result: {}.", rst);

    return rst;
}
