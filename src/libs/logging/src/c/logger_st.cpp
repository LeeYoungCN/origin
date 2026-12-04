/**
 * @file logger_st.cpp
 * @brief logger_st 实现。
 */
#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <memory>
#include <string_view>

#include "origin/common/debug/debug_logger.h"

#include "origin/logging/c/logging_c.h"
#include "origin/logging/loggers/async_logger.hpp"
#include "origin/logging/loggers/sync_logger.hpp"

#include "c/detail/common_c.hpp"

using namespace origin::logging;
using namespace origin::logging::c_api;

extern "C" {
LoggerSt* origin_create_sync_logger(const char* name,
                                    const SinkSt* const sinks[],
                                    const uint32_t count)
{
    try {
        if (name == nullptr) {
            ORIGIN_DEBUG_ERR("Create sync logger failed. name nullptr.")
            return nullptr;
        }

        if (sinks == nullptr || count == 0) {
            ORIGIN_DEBUG_ERR("Create sync logger failed. sinks nullptr or count is 0.")
            return nullptr;
        }
        return new LoggerSt(std::make_shared<SyncLogger>(name, sink_ptr_vector(sinks, count)));
    } catch (...) {
        return nullptr;
    }
}

LoggerSt* origin_create_async_logger(const char* name,
                                     const SinkSt* const sinks[],
                                     const uint32_t count,
                                     const TaskPoolSt* taskPool)
{
    try {
        if (name == nullptr) {
            ORIGIN_DEBUG_ERR("Create async logger failed. name nullptr.")
            return nullptr;
        }

        if (sinks == nullptr || count == 0) {
            ORIGIN_DEBUG_ERR("Create async logger failed. sinks nullptr or count is 0.")
            return nullptr;
        }

        if (taskPool) {
            return new LoggerSt(
                std::make_shared<AsyncLogger>(name, sink_ptr_vector(sinks, count), taskPool->ptr));
        }
        return new struct LoggerSt(
            std::make_shared<AsyncLogger>(name, sink_ptr_vector(sinks, count)));
    } catch (...) {
        return nullptr;
    }
}

void origin_destroy_logger(LoggerSt* logger)
{
    if (logger == nullptr) {
        return;
    }
    try {
        if (logger->ptr != nullptr) {
            ORIGIN_DEBUG_DBG("Release logger. Name: [{}], UseCnt: {}.",
                             logger->ptr->name(),
                             logger->ptr.use_count());
            logger->ptr.reset();
        }
    } catch (...) {
        // C ABI 边界不允许异常穿出；析构仍需继续。
    }
    delete logger;
}

const char* origin_logger_name(const LoggerSt* logger)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_WARN("Get logger name failed. {}", LOGGER_NULL_LOG);
            return "";
        }
        return logger->ptr->name().data();
    } catch (...) {
        return "";
    }
}

void origin_logger_set_level(const LoggerSt* logger, const LogLevelC level)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_ERR("Logger set level failed. {}", LOGGER_NULL_LOG);
            return;
        }

        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERR("Logger set level failed. Name: [{}]. {}",
                             logger->ptr->name(),
                             LOG_LEVEL_C_INVALID_LOG);
            return;
        }
        logger->ptr->set_level(c_to_cpp_log_level(level));
    } catch (...) {
    }
}

bool origin_logger_should_log(const LoggerSt* logger, const LogLevelC level)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_WARN("Logger should log failed. {}", LOGGER_NULL_LOG);
            return false;
        }

        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_WARN("Logger should log failed. Name: [{}]. {}",
                              logger->ptr->name(),
                              LOG_LEVEL_C_INVALID_LOG);
            return false;
        }
        return logger->ptr->should_log(c_to_cpp_log_level(level));
    } catch (...) {
        return false;
    }
}

LogLevelC origin_logger_level(const LoggerSt* logger)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_WARN("Logger get level failed. {}", LOGGER_NULL_LOG);
            return LOG_LEVEL_C_OFF;
        }
        return cpp_to_c_log_level(logger->ptr->level());
    } catch (...) {
        return LOG_LEVEL_C_OFF;
    }
}

void origin_logger_flush_on(const LoggerSt* logger, const LogLevelC level)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_ERR("Logger flush on failed. {}", LOGGER_NULL_LOG);
            return;
        }

        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERR("Logger flush on failed. Name: [{}]. {}",
                             logger->ptr->name(),
                             LOG_LEVEL_C_INVALID_LOG);
            return;
        }

        logger->ptr->flush_on(c_to_cpp_log_level(level));
    } catch (...) {
    }
}

bool origin_logger_should_flush(const LoggerSt* logger, const LogLevelC level)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_WARN("Logger should flush failed. {}", LOGGER_NULL_LOG);
            return false;
        }

        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_WARN("Logger should flush failed. Name: [{}]. {}",
                              logger->ptr->name(),
                              LOG_LEVEL_C_INVALID_LOG);
            return false;
        }
        return logger->ptr->should_flush(c_to_cpp_log_level(level));
    } catch (...) {
        return false;
    }
}

LogLevelC origin_logger_flush_level(const LoggerSt* logger)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_WARN("Logger get flush level. {}", LOGGER_NULL_LOG);
            return LOG_LEVEL_C_OFF;
        }
        return cpp_to_c_log_level(logger->ptr->flush_level());
    } catch (...) {
        return LOG_LEVEL_C_OFF;
    }
}

void origin_logger_set_pattern(const LoggerSt* logger, const char* pattern)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_ERR("Logger set pattern failed. {}", LOGGER_NULL_LOG);
            return;
        }

        if (pattern == nullptr) {
            ORIGIN_DEBUG_ERR("Logger set pattern failed. Name: [{}]. pattern nullptr.",
                             logger->ptr->name());
            return;
        }

        logger->ptr->set_pattern(pattern);
    } catch (...) {
    }
}

void origin_logger_set_formatter(const LoggerSt* logger, const FormatterSt* formatter)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_ERR("Logger set formatter failed. {}", LOGGER_NULL_LOG);
            return;
        }

        if (PTR_INVALID(formatter)) {
            ORIGIN_DEBUG_ERR("Logger set formatter failed. Name: [{}]. {}",
                             logger->ptr->name(),
                             FORMATTER_NULL_LOG);
            return;
        }
        logger->ptr->set_formatter(formatter->ptr->clone());
    } catch (...) {
    }
}

void origin_logger_flush(const LoggerSt* logger)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_ERR("Logger flush failed. {}", LOGGER_NULL_LOG);
            return;
        }
        logger->ptr->flush();
    } catch (...) {
    }
}

void origin_logger_log(const LoggerSt* logger,
                       const char* file,
                       const int line,
                       const char* func,
                       const LogLevelC level,
                       const char* format,
                       ...)
{
    try {
        if (PTR_INVALID(logger)) {
            ORIGIN_DEBUG_ERR("Logger log failed. {}", LOGGER_NULL_LOG);
            return;
        }
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERR(
                "Logger log failed. Name: [{}]. {}", logger->ptr->name(), LOG_LEVEL_C_INVALID_LOG);
            return;
        }
        if (format == nullptr) {
            ORIGIN_DEBUG_ERR("Logger log failed. Name: [{}]. format nullptr.", logger->ptr->name());
            return;
        }
        va_list args;
        va_start(args, format);
        try {
            origin_log_it(logger->ptr, file, line, func, c_to_cpp_log_level(level), format, args);
        } catch (...) {
        }
        va_end(args);
    } catch (...) {
    }
}
}
