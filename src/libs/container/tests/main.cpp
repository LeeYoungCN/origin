/**
 * @file main.cpp
 * @brief 测试入口。
 */
#include "gtest/gtest.h"

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/version.h"

int main(int argc, char* argv[])
{
    origin::debug::DebugLogger::instance().set_level(origin::debug::Level::Info);
    ORIGIN_DEBUG_INFO("Running main() from {}", __FILE__);
    ORIGIN_DEBUG_INFO("Origin {}", origin::version());
    if (!origin::headers_match_binary()) {
        ORIGIN_DEBUG_ERROR("Header/binary version mismatch: headers={} binary={}",
                         origin::compiled_version().string,
                         origin::version());
    }
    testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}
