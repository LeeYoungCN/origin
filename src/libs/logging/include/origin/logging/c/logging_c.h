#ifndef ORIGIN_LOGGING_C_LOGGING_C_H
#define ORIGIN_LOGGING_C_LOGGING_C_H

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

#include <stdbool.h>  // C17 及更早的实现没有 bool 关键字，C 接口必须显式包含
#include <stdint.h>

#include "origin/logging/detail/constants.h"
#include "origin/logging/detail/logging_api.h"

typedef struct LoggerSt LoggerSt;
typedef struct SinkSt SinkSt;
typedef struct FormatterSt FormatterSt;
typedef struct TaskPoolSt TaskPoolSt;

typedef enum {
    LOG_LEVEL_C_TRACE = LOG_LEVEL_VALUE_TRACE,
    LOG_LEVEL_C_DEBUG = LOG_LEVEL_VALUE_DEBUG,
    LOG_LEVEL_C_INFO = LOG_LEVEL_VALUE_INFO,
    LOG_LEVEL_C_WARN = LOG_LEVEL_VALUE_WARN,
    LOG_LEVEL_C_ERROR = LOG_LEVEL_VALUE_ERROR,
    LOG_LEVEL_C_FATAL = LOG_LEVEL_VALUE_FATAL,
    LOG_LEVEL_C_OFF = LOG_LEVEL_VALUE_OFF
} LogLevelC;

LOGGING_API const char* origin_log_level_full_name(LogLevelC level);
LOGGING_API const char* origin_log_level_abbr_name(LogLevelC level);

#pragma region Logger
LOGGING_API LoggerSt* origin_create_sync_logger(const char* name,
                                                const SinkSt* const sinks[],
                                                uint32_t count);
LOGGING_API LoggerSt* origin_create_async_logger(const char* name,
                                                 const SinkSt* const sinks[],
                                                 uint32_t count,
                                                 const TaskPoolSt* taskPool);
LOGGING_API LoggerSt* origin_create_async_logger_use_root_tp(const char* name,
                                                             const SinkSt* const sinks[],
                                                             uint32_t count);
LOGGING_API void origin_destroy_logger(LoggerSt* logger);

LOGGING_API const char* origin_logger_name(const LoggerSt* logger);

LOGGING_API void origin_logger_set_level(LoggerSt const* logger, LogLevelC level);
LOGGING_API bool origin_logger_should_log(LoggerSt const* logger, LogLevelC level);
LOGGING_API LogLevelC origin_logger_level(LoggerSt const* logger);

LOGGING_API void origin_logger_flush_on(LoggerSt const* logger, LogLevelC level);
LOGGING_API bool origin_logger_should_flush(LoggerSt const* logger, LogLevelC level);
LOGGING_API LogLevelC origin_logger_flush_level(LoggerSt const* logger);

LOGGING_API void origin_logger_set_pattern(const LoggerSt* logger, const char* pattern);
LOGGING_API void origin_logger_set_formatter(const LoggerSt* logger, const FormatterSt* formatter);

LOGGING_API void origin_logger_flush(const LoggerSt* logger);

LOGGING_API void origin_logger_log(const LoggerSt* logger,
                                   const char* file,
                                   int line,
                                   const char* func,
                                   LogLevelC level,
                                   const char* format,
                                   ...);
#pragma endregion

#pragma region Sink
LOGGING_API SinkSt* origin_create_stdout_sink();
LOGGING_API SinkSt* origin_create_stderr_sink();
LOGGING_API SinkSt* origin_create_basic_file_sink(const char* file, bool overwrite);
LOGGING_API SinkSt* origin_create_daily_file_sink(
    const char* file, uint32_t hour, uint32_t minute, uint32_t maxFiles, bool overwrite);
LOGGING_API SinkSt* origin_create_rotating_file_sink(const char* file,
                                                     uint32_t maxFileSize,
                                                     uint32_t maxFiles,
                                                     bool rotateOnOpen);

LOGGING_API void origin_destroy_sink(SinkSt* sink);

LOGGING_API void origin_sink_set_level(const SinkSt* sink, LogLevelC level);
LOGGING_API bool origin_sink_should_log(const SinkSt* sink, LogLevelC level);
LOGGING_API LogLevelC origin_sink_level(const SinkSt* sink);

LOGGING_API void origin_sink_set_pattern(const SinkSt* sink, const char* pattern);
LOGGING_API void origin_sink_set_formatter(const SinkSt* sink, const FormatterSt* formatter);
#pragma endregion

#pragma region Formatter
LOGGING_API FormatterSt* origin_create_pattern_formatter(const char* pattern);
LOGGING_API void origin_destroy_formatter(FormatterSt* formatter);
#pragma endregion

#pragma region Task pool
LOGGING_API TaskPoolSt* origin_create_task_pool(uint32_t capacity, uint32_t threadCnt);
// 使用默认容量与工作线程数创建线程池；参数不合法或内存不足时返回 NULL。
LOGGING_API TaskPoolSt* origin_create_task_pool_default();
LOGGING_API void origin_destroy_task_pool(TaskPoolSt* taskPool);
#pragma endregion

#pragma region Root logger
LOGGING_API LoggerSt* origin_logging_root_logger();
LOGGING_API void origin_logging_set_root_logger(const LoggerSt* logger);

LOGGING_API void origin_logging_set_level(LogLevelC level);
LOGGING_API bool origin_logging_should_log(LogLevelC level);
LOGGING_API LogLevelC origin_logging_level();

LOGGING_API void origin_logging_flush_on(LogLevelC level);
LOGGING_API bool origin_logging_should_flush(LogLevelC level);
LOGGING_API LogLevelC origin_logging_flush_level();

LOGGING_API void origin_logging_set_pattern(const char* pattern);
LOGGING_API void origin_logging_set_formatter(const FormatterSt* formatter);

LOGGING_API void origin_logging_flush();
LOGGING_API void origin_logging_log(
    const char* file, int line, const char* func, LogLevelC level, const char* format, ...);
#pragma endregion

#pragma region Registry
LOGGING_API bool origin_logging_register_logger(const LoggerSt* logger);
LOGGING_API void origin_logging_register_or_replace_logger(const LoggerSt* logger);
LOGGING_API void origin_logging_remove_logger(const char* name);
LOGGING_API void origin_logging_remove_all();
LOGGING_API LoggerSt* origin_logging_get_logger(const char* name);
LOGGING_API bool origin_logging_is_logger_exists(const char* name);

LOGGING_API bool origin_logging_set_root_task_pool(const TaskPoolSt* taskPool);
LOGGING_API TaskPoolSt* origin_logging_root_task_pool();
#pragma endregion

#pragma region Logging manager
LOGGING_API void origin_logging_initialize_logger(LoggerSt const* logger, bool autoRegister);
LOGGING_API void origin_logging_set_level_all(LogLevelC level);
LOGGING_API void origin_logging_flush_on_all(LogLevelC level);
LOGGING_API void origin_logging_set_pattern_all(const char* pattern);
LOGGING_API void origin_logging_set_formatter_all(FormatterSt const* formatter);
LOGGING_API void origin_logging_flush_all();
LOGGING_API void origin_logging_shutdown();
#pragma endregion

#ifdef __cplusplus
}
#endif  // __cplusplus

#define ORIGIN_LOGGING_LOG(level, fmt, ...) \
    origin_logging_log(__FILE__, __LINE__, __FUNCTION__, level, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGING_TRACE(fmt, ...) \
    ORIGIN_LOGGING_LOG(LOG_LEVEL_C_TRACE, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGING_DEBUG(fmt, ...) \
    ORIGIN_LOGGING_LOG(LOG_LEVEL_C_DEBUG, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGING_INFO(fmt, ...) \
    ORIGIN_LOGGING_LOG(LOG_LEVEL_C_INFO, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGING_WARN(fmt, ...) \
    ORIGIN_LOGGING_LOG(LOG_LEVEL_C_WARN, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGING_ERROR(fmt, ...) \
    ORIGIN_LOGGING_LOG(LOG_LEVEL_C_ERROR, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGING_FATAL(fmt, ...) \
    ORIGIN_LOGGING_LOG(LOG_LEVEL_C_FATAL, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGER_LOG(logger, level, fmt, ...) \
    origin_logger_log(                             \
        logger, __FILE__, __LINE__, __FUNCTION__, level, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGER_TRACE(logger, fmt, ...) \
    ORIGIN_LOGGER_LOG(logger, LOG_LEVEL_C_TRACE, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGER_DEBUG(logger, fmt, ...) \
    ORIGIN_LOGGER_LOG(logger, LOG_LEVEL_C_DEBUG, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGER_INFO(logger, fmt, ...) \
    ORIGIN_LOGGER_LOG(logger, LOG_LEVEL_C_INFO, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGER_WARN(logger, fmt, ...) \
    ORIGIN_LOGGER_LOG(logger, LOG_LEVEL_C_WARN, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGER_ERROR(logger, fmt, ...) \
    ORIGIN_LOGGER_LOG(logger, LOG_LEVEL_C_ERROR, fmt __VA_OPT__(, ) __VA_ARGS__);

#define ORIGIN_LOGGER_FATAL(logger, fmt, ...) \
    ORIGIN_LOGGER_LOG(logger, LOG_LEVEL_C_FATAL, fmt __VA_OPT__(, ) __VA_ARGS__);

#endif  // ORIGIN_LOGGING_C_LOGGING_C_H
