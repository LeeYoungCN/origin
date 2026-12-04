/**
 * @file log_level_c.cpp
 * @brief log_level_c 实现。
 */
#include <cstdint>

#include "origin/logging/c/logging_c.h"
#include "origin/logging/log_level.hpp"

#include "detail/common_c.hpp"

using namespace origin::logging;
using namespace c_api;

static_assert(static_cast<uint32_t>(LogLevel::Trace) == LOG_LEVEL_C_TRACE);
static_assert(static_cast<uint32_t>(LogLevel::Debug) == LOG_LEVEL_C_DEBUG);
static_assert(static_cast<uint32_t>(LogLevel::Info) == LOG_LEVEL_C_INFO);
static_assert(static_cast<uint32_t>(LogLevel::Warn) == LOG_LEVEL_C_WARN);
static_assert(static_cast<uint32_t>(LogLevel::Error) == LOG_LEVEL_C_ERROR);
static_assert(static_cast<uint32_t>(LogLevel::Fatal) == LOG_LEVEL_C_FATAL);
static_assert(static_cast<uint32_t>(LogLevel::Off) == LOG_LEVEL_C_OFF);

extern "C" {
const char* origin_log_level_full_name(const LogLevelC level)
{
    if (log_level_c_invalid(level)) {
        return "UNKNOWN";
    }
    return log_level_full_name(c_to_cpp_log_level(level));
}

const char* origin_log_level_abbr_name(const LogLevelC level)
{
    if (log_level_c_invalid(level)) {
        return "UNK";
    }
    return log_level_abbr_name(c_to_cpp_log_level(level));
}
}
