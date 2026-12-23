/**
 * @file logging_c.cpp
 * @brief logging_c 实现。
 */
#include "origin/logging/c/logging_c.h"

#include <cstdarg>

#include "origin/common/base/singleton.h"
#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/logging.hpp"

#include "c/detail/common_c.hpp"
#include "detail/registry.hpp"

using namespace origin::logging;
using namespace origin::logging::c_api;

#define ROOT_LOGGER (INST(origin::logging::detail::Registry).root_logger())

extern "C" {
LoggerSt* origin_logging_root_logger()
{
    try {
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_WARN("Root logger nullptr.");
            return nullptr;
        }
        return new struct LoggerSt(ROOT_LOGGER);
    } catch (...) {
        return nullptr;
    }
}

void origin_logging_set_root_logger(const LoggerSt* logger)
{
    try {
        if (logger == nullptr) {
            ORIGIN_DEBUG_ERROR("Set root logger failed. logger nullptr.")
            return;
        }
        REGISTRY.set_root_logger(logger->ptr);
    } catch (...) {
    }
}

void origin_logging_set_level(const LogLevelC level)
{
    try {
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERROR("Root logger set level failed. {}", kLogLevelCInvalidLog);
            return;
        }
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_ERROR("Root logger set level failed. {}", kRootLoggerNullLog);
            return;
        }
        ROOT_LOGGER->set_level(c_to_cpp_log_level(level));
    } catch (...) {
    }
}

bool origin_logging_should_log(const LogLevelC level)
{
    try {
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERROR("Root logger should log failed. {}", kLogLevelCInvalidLog);
            return false;
        }
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_ERROR("Root logger should log failed. {}", kRootLoggerNullLog);
            return false;
        }
        return ROOT_LOGGER->should_log(c_to_cpp_log_level(level));
    } catch (...) {
        return false;
    }
}

LogLevelC origin_logging_level()
{
    try {
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_WARN("Root logger get log level failed. {}", kRootLoggerNullLog);
            return LOG_LEVEL_C_OFF;
        }
        return cpp_to_c_log_level(ROOT_LOGGER->level());
    } catch (...) {
        return LOG_LEVEL_C_OFF;
    }
}

void origin_logging_flush_on(const LogLevelC level)
{
    try {
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERROR("Root logger flush on failed. {}", kLogLevelCInvalidLog);
            return;
        }

        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_ERROR("Root logger flush on failed. {}", kRootLoggerNullLog);
            return;
        }

        ROOT_LOGGER->flush_on(c_to_cpp_log_level(level));
    } catch (...) {
    }
}

bool origin_logging_should_flush(const LogLevelC level)
{
    try {
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERROR("Root logger should flush failed. {}", kLogLevelCInvalidLog);
            return false;
        }
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_ERROR("Root logger should flush failed. {}", kRootLoggerNullLog);
            return false;
        }
        return ROOT_LOGGER->should_flush(c_to_cpp_log_level(level));
    } catch (...) {
        return false;
    }
}

LogLevelC origin_logging_flush_level()
{
    try {
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_ERROR("Root logger get flush level failed. {}", kRootLoggerNullLog);
            return LOG_LEVEL_C_OFF;
        }
        return cpp_to_c_log_level(ROOT_LOGGER->flush_level());
    } catch (...) {
        return LOG_LEVEL_C_OFF;
    }
}

void origin_logging_set_pattern(const char* pattern)
{
    try {
        if (pattern == nullptr) {
            ORIGIN_DEBUG_ERROR("Root logger set pattern failed. pattern nullptr.");
            return;
        }
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_ERROR("Root logger set pattern failed. {}", kRootLoggerNullLog);
            return;
        }
        ROOT_LOGGER->set_pattern(pattern);
    } catch (...) {
    }
}

void origin_logging_set_formatter(const FormatterSt* formatter)
{
    try {
        if (PTR_INVALID(formatter)) {
            ORIGIN_DEBUG_ERROR("Root logger set formatter failed. formatter nullptr.");
            return;
        }
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_ERROR("Root logger set formatter failed. {}", kRootLoggerNullLog);
            return;
        }
        ROOT_LOGGER->set_formatter(formatter->ptr->clone());
    } catch (...) {
    }
}

void origin_logging_flush()
{
    try {
        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_ERROR("Root logger flush failed. {}", kRootLoggerNullLog);
            return;
        }
        ROOT_LOGGER->flush();
    } catch (...) {
    }
}

void origin_logging_log(
    const char* file, const int line, const char* func, LogLevelC level, const char* format, ...)
{
    try {
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_WARN("Root logger log failed. {}", kLogLevelCInvalidLog);
            return;
        }

        if (format == nullptr) {
            ORIGIN_DEBUG_WARN("Root logger log failed. format nullptr.");
            return;
        }

        if (!ROOT_LOGGER) {
            ORIGIN_DEBUG_WARN("Root logger log failed. {}", kRootLoggerNullLog);
            return;
        }

        va_list args;
        va_start(args, format);
        try {
            origin_log_it(ROOT_LOGGER, file, line, func, c_to_cpp_log_level(level), format, args);
        } catch (...) {
        }
        va_end(args);
    } catch (...) {
    }
}

bool origin_logging_register_logger(const LoggerSt* logger)
{
    try {
        if (logger == nullptr) {
            ORIGIN_DEBUG_ERROR("Register logger failed. logger nullptr.");
            return false;
        }
        return REGISTRY.register_logger(logger->ptr);
    } catch (...) {
        return false;
    }
}

void origin_logging_register_or_replace_logger(const LoggerSt* logger)
{
    try {
        if (logger == nullptr) {
            ORIGIN_DEBUG_ERROR("Register logger failed. logger nullptr.");
            return;
        }

        REGISTRY.register_or_replace_logger(logger->ptr);
    } catch (...) {
    }
}

void origin_logging_remove_logger(const char* name)
{
    try {
        if (name == nullptr) {
            ORIGIN_DEBUG_ERROR("Remove logger failed. name nullptr.");
            return;
        }
        REGISTRY.remove_logger(name);
    } catch (...) {
    }
}

void origin_logging_remove_all()
{
    try {
        REGISTRY.remove_all();
    } catch (...) {
    }
}

LoggerSt* origin_logging_get_logger(const char* name)
{
    try {
        if (name == nullptr) {
            ORIGIN_DEBUG_ERROR("Get logger failed. name nullptr.");
            return nullptr;
        }
        const auto logger = REGISTRY.get_logger(name);
        if (logger == nullptr) {
            return nullptr;
        }
        return new LoggerSt(logger);
    } catch (...) {
        return nullptr;
    }
}

bool origin_logging_is_logger_exists(const char* name)
{
    try {
        if (name == nullptr) {
            ORIGIN_DEBUG_ERROR("Check logger exists failed. name nullptr.");
            return false;
        }
        return REGISTRY.exists(name);
    } catch (...) {
        return false;
    }
}

bool origin_logging_set_root_task_pool(const TaskPoolSt* task_pool)
{
    try {
        if (task_pool == nullptr) {
            ORIGIN_DEBUG_ERROR("Set root task pool failed. task_pool nullptr.");
            return false;
        }
        return REGISTRY.set_root_task_pool(task_pool->ptr);
    } catch (...) {
        return false;
    }
}

TaskPoolSt* origin_logging_root_task_pool()
{
    try {
        const auto task_pool = REGISTRY.root_task_pool();
        if (task_pool == nullptr) {
            ORIGIN_DEBUG_ERROR("Root task pool is nullptr.");
            return nullptr;
        }
        return new struct TaskPoolSt(task_pool);
    } catch (...) {
        return nullptr;
    }
}

void origin_logging_initialize_logger(LoggerSt const* logger, bool auto_register)
{
    try {
        if (logger == nullptr) {
            ORIGIN_DEBUG_ERROR("Initialize logger failed. logger nullptr.");
            return;
        }
        REGISTRY.initialize_logger(logger->ptr, auto_register);
    } catch (...) {
    }
}

void origin_logging_set_level_all(LogLevelC level)
{
    try {
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERROR("Set level all failed. {}", kLogLevelCInvalidLog);
            return;
        }
        REGISTRY.set_level_all(c_to_cpp_log_level(level));
    } catch (...) {
    }
}

void origin_logging_flush_on_all(const LogLevelC level)
{
    try {
        if (log_level_c_invalid(level)) {
            ORIGIN_DEBUG_ERROR("Flush on all failed. {}", kLogLevelCInvalidLog);
            return;
        }
        REGISTRY.flush_on_all(c_to_cpp_log_level(level));
    } catch (...) {
    }
}

void origin_logging_set_pattern_all(const char* pattern)
{
    try {
        if (pattern == nullptr) {
            ORIGIN_DEBUG_ERROR("Set pattern all failed. pattern nullptr.");
            return;
        }
        REGISTRY.set_pattern_all(pattern);
    } catch (...) {
    }
}

void origin_logging_set_formatter_all(const FormatterSt* formatter)
{
    try {
        if (PTR_INVALID(formatter)) {
            ORIGIN_DEBUG_ERROR("Set formatter all failed. {}", kFormatterNullLog);
            return;
        }

        REGISTRY.set_formatter_all(formatter->ptr->clone());
    } catch (...) {
    }
}

void origin_logging_flush_all()
{
    try {
        flush_all();
    } catch (...) {
    }
}

void origin_logging_shutdown()
{
    try {
        REGISTRY.shutdown();
    } catch (...) {
    }
}
}
