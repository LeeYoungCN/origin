/**
 * @file debug_logger_c.h
 * @brief 调试日志 C 接口。
 */
#ifndef ORIGIN_COMMON_DEBUG_DEBUG_LOGGER_C_H
#define ORIGIN_COMMON_DEBUG_DEBUG_LOGGER_C_H

#ifndef __cplusplus
#include <stdbool.h>  // C 下 bool 来自 stdbool.h；C++ 内建 bool，无需包含
#endif

#include "origin/common/common_api.h"
#include "origin/common/debug/debug_levels.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ORIGIN_DEBUG_LEVEL_TRACE = ORIGIN_DEBUG_LEVEL_VALUE_TRACE,
    ORIGIN_DEBUG_LEVEL_DEBUG = ORIGIN_DEBUG_LEVEL_VALUE_DEBUG,
    ORIGIN_DEBUG_LEVEL_INFO = ORIGIN_DEBUG_LEVEL_VALUE_INFO,
    ORIGIN_DEBUG_LEVEL_WARN = ORIGIN_DEBUG_LEVEL_VALUE_WARN,
    ORIGIN_DEBUG_LEVEL_ERROR = ORIGIN_DEBUG_LEVEL_VALUE_ERROR,
    ORIGIN_DEBUG_LEVEL_FATAL = ORIGIN_DEBUG_LEVEL_VALUE_FATAL,
    ORIGIN_DEBUG_LEVEL_OFF = ORIGIN_DEBUG_LEVEL_VALUE_OFF
} OriginDebugLevel;

typedef enum {
    ORIGIN_DEBUG_OUTPUT_STDOUT = 0,  // 所有级别写 stdout（默认行为）
    ORIGIN_DEBUG_OUTPUT_STDERR = 1,  // 所有级别写 stderr
    ORIGIN_DEBUG_OUTPUT_FILE   = 2   // 所有级别写 UTF-8 路径指定的文件
} OriginDebugOutput;

// 设置输出目标；失败时保持原输出不变。
// STDOUT / STDERR 忽略 utf8_path 与 overwrite（utf8_path 可为 NULL）；
// FILE 要求 utf8_path 为非空合法 UTF-8 路径，overwrite=false 追加、true 截断覆盖。
COMMON_API bool origin_debug_logger_set_output(
    OriginDebugOutput output, const char* utf8_path, bool overwrite);

COMMON_API OriginDebugLevel origin_debug_logger_get_level(void);

COMMON_API void origin_debug_logger_set_level(OriginDebugLevel level);

COMMON_API bool origin_debug_logger_should_log(OriginDebugLevel level);

COMMON_API void origin_debug_logger_log(
    const char* file, int line, const char* func, OriginDebugLevel level, const char* format, ...);

#ifdef __cplusplus
}
#endif

// 调试日志 C 便捷宏：printf 风格，格式串并入可变参数以兼容 C99 及以后标准。
#define ORIGIN_DEBUG_C_NOOP ((void)0)

#define ORIGIN_DEBUG_C_LOGGER(level, ...)                                          \
    do {                                                                           \
        origin_debug_logger_log(__FILE__, __LINE__, __func__, level, __VA_ARGS__); \
    } while (0)

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_TRACE
#define ORIGIN_DEBUG_C_TRACE(...) ORIGIN_DEBUG_C_LOGGER(ORIGIN_DEBUG_LEVEL_TRACE, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_C_TRACE(...) ORIGIN_DEBUG_C_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_DEBUG
#define ORIGIN_DEBUG_C_DBG(...) ORIGIN_DEBUG_C_LOGGER(ORIGIN_DEBUG_LEVEL_DEBUG, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_C_DBG(...) ORIGIN_DEBUG_C_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_INFO
#define ORIGIN_DEBUG_C_INFO(...) ORIGIN_DEBUG_C_LOGGER(ORIGIN_DEBUG_LEVEL_INFO, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_C_INFO(...) ORIGIN_DEBUG_C_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_WARN
#define ORIGIN_DEBUG_C_WARN(...) ORIGIN_DEBUG_C_LOGGER(ORIGIN_DEBUG_LEVEL_WARN, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_C_WARN(...) ORIGIN_DEBUG_C_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_ERROR
#define ORIGIN_DEBUG_C_ERROR(...) ORIGIN_DEBUG_C_LOGGER(ORIGIN_DEBUG_LEVEL_ERROR, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_C_ERROR(...) ORIGIN_DEBUG_C_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_FATAL
#define ORIGIN_DEBUG_C_FATAL(...) ORIGIN_DEBUG_C_LOGGER(ORIGIN_DEBUG_LEVEL_FATAL, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_C_FATAL(...) ORIGIN_DEBUG_C_NOOP;
#endif

#endif  // ORIGIN_COMMON_DEBUG_DEBUG_LOGGER_C_H
