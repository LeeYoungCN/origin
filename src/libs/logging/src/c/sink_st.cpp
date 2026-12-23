/**
 * @file sink_st.cpp
 * @brief sink_st 实现。
 */
#include <cstdint>
#include <memory>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/c/logging_c.h"
#include "origin/logging/sinks/basic_file_sink.hpp"
#include "origin/logging/sinks/daily_file_sink.hpp"
#include "origin/logging/sinks/rotating_file_sink.hpp"
#include "origin/logging/sinks/stderr_sink.hpp"
#include "origin/logging/sinks/stdout_sink.hpp"

#include "c/detail/common_c.hpp"

using namespace origin::logging;
using namespace origin::logging::c_api;

extern "C" {
SinkSt* origin_create_stdout_sink()
{
    try {
        return new SinkSt(std::make_shared<StdoutSink>());
    } catch (...) {
        return nullptr;
    }
}

SinkSt* origin_create_stderr_sink()
{
    try {
        return new SinkSt(std::make_shared<StderrSink>());
    } catch (...) {
        return nullptr;
    }
}

SinkSt* origin_create_basic_file_sink(const char* file, const bool overwrite)
{
    try {
        if (file == nullptr) {
            ORIGIN_DEBUG_ERROR("Create basic file sink failed. file nullptr.");
            return nullptr;
        }
        return new SinkSt(std::make_shared<BasicFileSink>(file, overwrite));
    } catch (...) {
        return nullptr;
    }
}

SinkSt* origin_create_daily_file_sink(const char* file,
                                      const uint32_t hour,
                                      const uint32_t minute,
                                      const uint32_t max_files,
                                      const bool overwrite)
{
    try {
        if (file == nullptr) {
            ORIGIN_DEBUG_ERROR("Create daily file sink failed. file nullptr.");
            return nullptr;
        }
        return new SinkSt(
            std::make_shared<DailyFileSink>(file, hour, minute, max_files, overwrite));
    } catch (...) {
        return nullptr;
    }
}

SinkSt* origin_create_rotating_file_sink(const char* file,
                                         const uint32_t max_file_size,
                                         const uint32_t max_files,
                                         const bool rotate_on_open)
{
    try {
        if (file == nullptr) {
            ORIGIN_DEBUG_ERROR("Create rotating file sink failed. file nullptr.");
            return nullptr;
        }
        return new SinkSt(
            std::make_shared<RotatingFileSink>(file, max_file_size, max_files, rotate_on_open));
    } catch (...) {
        return nullptr;
    }
}

void origin_destroy_sink(SinkSt* sink)
{
    if (sink == nullptr) {
        return;
    }
    try {
        if (sink->ptr != nullptr) {
            ORIGIN_DEBUG_DBG(
                "Release SinkSt. UseCnt: {}. {}", sink->ptr.use_count(), sink->ptr->param_string());
            sink->ptr.reset();
        }
    } catch (...) {
        // C ABI 边界不允许异常穿出；析构仍需继续。
    }
    delete sink;
}

void origin_sink_set_level(const SinkSt* sink, const LogLevelC level)
{
    try {
        if (PTR_INVALID(sink)) {
            ORIGIN_DEBUG_ERROR("Sink set level failed. {}", kSinkNullLog);
            return;
        }
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERROR("Sink set level failed. param: [{}]. {}",
                               sink->ptr->param_string(),
                               kLogLevelCInvalidLog);
            return;
        }
        sink->ptr->set_level(c_to_cpp_log_level(level));
    } catch (...) {
    }
}

bool origin_sink_should_log(const SinkSt* sink, const LogLevelC level)
{
    try {
        if (PTR_INVALID(sink)) {
            ORIGIN_DEBUG_WARN("Sink should log failed. {}", kSinkNullLog);
            return false;
        }
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_WARN("Sink should log failed. param: [{}]. {}",
                              sink->ptr->param_string(),
                              kLogLevelCInvalidLog);
            return false;
        }
        return sink->ptr->should_log(c_to_cpp_log_level(level));
    } catch (...) {
        return false;
    }
}

LogLevelC origin_sink_level(const SinkSt* sink)
{
    try {
        if (PTR_INVALID(sink)) {
            ORIGIN_DEBUG_ERROR("Sink get level failed. {}", kSinkNullLog);
            return LOG_LEVEL_C_OFF;
        }
        return cpp_to_c_log_level(sink->ptr->level());
    } catch (...) {
        return LOG_LEVEL_C_OFF;
    }
}

void origin_sink_set_pattern(const SinkSt* sink, const char* pattern)
{
    try {
        if (PTR_INVALID(sink)) {
            ORIGIN_DEBUG_ERROR("Sink set pattern failed. {}", kSinkNullLog);
            return;
        }
        if (pattern == nullptr) {
            ORIGIN_DEBUG_ERROR("Sink set pattern failed. pattern nullptr.");
            return;
        }
        sink->ptr->set_pattern(pattern);
    } catch (...) {
    }
}

void origin_sink_set_formatter(const SinkSt* sink, const FormatterSt* formatter)
{
    try {
        if (PTR_INVALID(sink)) {
            ORIGIN_DEBUG_ERROR("Sink set formatter failed. {}", kSinkNullLog);
            return;
        }
        if (PTR_INVALID(formatter)) {
            ORIGIN_DEBUG_ERROR("Sink set formatter failed. {}", kFormatterNullLog);
            return;
        }
        sink->ptr->set_formatter(formatter->ptr->clone());
    } catch (...) {
    }
}
}
