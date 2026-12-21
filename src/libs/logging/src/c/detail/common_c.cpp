/**
 * @file common_c.cpp
 * @brief common_c 实现。
 */
#include "c/detail/common_c.hpp"

#include <cstdarg>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#include "origin/strings/strings.h"

#include "origin/logging/c/logging_c.h"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging::c_api {
bool log_level_c_invalid(const LogLevelC level)
{
    return (level > LOG_LEVEL_C_OFF || level < LOG_LEVEL_C_TRACE);
}

LogLevel c_to_cpp_log_level(const LogLevelC level)
{
    switch (level) {
        case LOG_LEVEL_C_TRACE:
            return LogLevel::Trace;
        case LOG_LEVEL_C_DEBUG:
            return LogLevel::Debug;
        case LOG_LEVEL_C_INFO:
            return LogLevel::Info;
        case LOG_LEVEL_C_WARN:
            return LogLevel::Warn;
        case LOG_LEVEL_C_ERROR:
            return LogLevel::Error;
        case LOG_LEVEL_C_FATAL:
            return LogLevel::Fatal;
        case LOG_LEVEL_C_OFF:
            return LogLevel::Off;
        default:
            throw std::invalid_argument(kLogLevelCInvalidLog.data());
    }
}

LogLevelC cpp_to_c_log_level(const LogLevel level)
{
    switch (level) {
        case LogLevel::Trace:
            return LOG_LEVEL_C_TRACE;
        case LogLevel::Debug:
            return LOG_LEVEL_C_DEBUG;
        case LogLevel::Info:
            return LOG_LEVEL_C_INFO;
        case LogLevel::Warn:
            return LOG_LEVEL_C_WARN;
        case LogLevel::Error:
            return LOG_LEVEL_C_ERROR;
        case LogLevel::Fatal:
            return LOG_LEVEL_C_FATAL;
        case LogLevel::Off:
            return LOG_LEVEL_C_OFF;
        default:
            throw std::invalid_argument("LogLevel invalid.");
    }
}

std::vector<std::shared_ptr<Sink>> sink_ptr_vector(const SinkSt* const sinks[],
                                                   const uint32_t sink_cnt)
{
    std::vector<std::shared_ptr<Sink>> sink_ptrs;
    if (sinks != nullptr && sink_cnt > 0) {
        sink_ptrs.reserve(sink_cnt);
        for (uint32_t i = 0; i < sink_cnt; ++i) {
            if (sinks[i] != nullptr) {
                sink_ptrs.emplace_back(sinks[i]->ptr);
            } else {
                sink_ptrs.emplace_back(nullptr);
            }
        }
    }
    return sink_ptrs;
}

void origin_log_it(const std::shared_ptr<Logger>& logger,
                   const char* file,
                   const int line,
                   const char* func,
                   const LogLevel level,
                   const char* format,
                   va_list args)
{
    if (!logger->should_log(level)) {
        return;
    }

    logger->log(
        LogSource(file, line, func), level, origin::strings::va_list_to_string(format, args));
}
}  // namespace origin::logging::c_api
