/**
 * @file logging_c.h
 * @brief 日志 C API。
 */
#ifndef ORIGIN_LOGGING_C_LOGGING_C_H
#define ORIGIN_LOGGING_C_LOGGING_C_H

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

#include <stdbool.h>  // C17 及更早的实现没有 bool 关键字，C 接口必须显式包含
#include <stdint.h>

#include "origin/logging/detail/constants.h"
#include "origin/logging/detail/logging_api.h"

/**
 * @brief C ABI 的 logger 句柄（不透明类型）。
 *
 * 由 `origin_create_*_logger()` / `origin_logging_root_logger()` /
 * `origin_logging_get_logger()` 创建，必须用 `origin_destroy_logger()` 释放。
 */
typedef struct LoggerSt LoggerSt;
/**
 * @brief C ABI 的 sink 句柄（不透明类型）。
 *
 * 由 `origin_create_*_sink()` 创建，必须用 `origin_destroy_sink()` 释放；
 * logger 内部持有 sink 的共享引用，释放句柄后 logger 仍可继续使用该 sink。
 */
typedef struct SinkSt SinkSt;
/**
 * @brief C ABI 的 formatter 句柄（不透明类型）。
 *
 * 由 `origin_create_pattern_formatter()` 创建，必须用 `origin_destroy_formatter()` 释放。
 */
typedef struct FormatterSt FormatterSt;
/**
 * @brief C ABI 的 task pool 句柄（不透明类型）。
 *
 * 由 `origin_create_task_pool*()` 创建，必须用 `origin_destroy_task_pool()` 释放；
 * 异步 logger 只持有弱引用，释放后异步 logger 回退为同步写。
 */
typedef struct TaskPoolSt TaskPoolSt;

/// @brief C 侧日志级别，数值与 C++ 的 `LogLevel` 一致。
typedef enum {
    LOG_LEVEL_C_TRACE = LOG_LEVEL_VALUE_TRACE,  // TRACE，最低级别
    LOG_LEVEL_C_DEBUG = LOG_LEVEL_VALUE_DEBUG,  // DEBUG
    LOG_LEVEL_C_INFO = LOG_LEVEL_VALUE_INFO,    // INFO，logger 默认级别
    LOG_LEVEL_C_WARN = LOG_LEVEL_VALUE_WARN,    // WARN
    LOG_LEVEL_C_ERROR = LOG_LEVEL_VALUE_ERROR,  // ERROR
    LOG_LEVEL_C_FATAL = LOG_LEVEL_VALUE_FATAL,  // FATAL
    LOG_LEVEL_C_OFF = LOG_LEVEL_VALUE_OFF       // OFF，关闭日志
} LogLevelC;

/**
 * @brief 返回级别全名（如 `INFO`）。
 *
 * @param level 日志级别
 * @return 静态字符串，无需释放；非法级别返回 `"UNKNOWN"`
 */
LOGGING_API const char* origin_log_level_full_name(LogLevelC level);

/**
 * @brief 返回级别缩写（如 `I`）。
 *
 * @param level 日志级别
 * @return 静态字符串，无需释放；非法级别返回 `"UNK"`
 */
LOGGING_API const char* origin_log_level_abbr_name(LogLevelC level);

#pragma region Logger
/**
 * @brief 创建同步 logger。
 *
 * @param name logger 名称，不能为 NULL 或空串
 * @param sinks sink 数组，不能为 NULL，且数组内元素不能为 NULL
 * @param count sink 数量，不能为 0
 * @return 新建句柄；参数非法或创建失败返回 NULL
 * @note 只创建不注册，需要注册时调用 `origin_logging_register_logger()`
 */
LOGGING_API LoggerSt* origin_create_sync_logger(const char* name,
                                                const SinkSt* const sinks[],
                                                uint32_t count);
/**
 * @brief 创建异步 logger。
 *
 * @param name logger 名称，不能为 NULL 或空串
 * @param sinks sink 数组，不能为 NULL，且数组内元素不能为 NULL
 * @param count sink 数量，不能为 0
 * @param task_pool 任务池；传 NULL 时使用全局 root task pool
 * @return 新建句柄；参数非法、root task pool 未设置或创建失败返回 NULL
 * @note 任务队列满时写日志的调用会被阻塞
 */
LOGGING_API LoggerSt* origin_create_async_logger(const char* name,
                                                 const SinkSt* const sinks[],
                                                 uint32_t count,
                                                 const TaskPoolSt* task_pool);
/**
 * @brief 创建使用全局 root task pool 的异步 logger。
 *
 * @param name logger 名称，不能为 NULL 或空串
 * @param sinks sink 数组，不能为 NULL，且数组内元素不能为 NULL
 * @param count sink 数量，不能为 0
 * @return 新建句柄；root task pool 未设置或创建失败返回 NULL
 */
LOGGING_API LoggerSt* origin_create_async_logger_use_root_tp(const char* name,
                                                             const SinkSt* const sinks[],
                                                             uint32_t count);
/**
 * @brief 释放 logger 句柄。
 *
 * @param logger 句柄；传 NULL 时直接返回
 * @note 只释放句柄持有的引用，已注册到 Registry 的 logger 仍存活
 */
LOGGING_API void origin_destroy_logger(LoggerSt* logger);

/**
 * @brief 返回 logger 名称。
 *
 * @param logger 句柄
 * @return 指向 logger 内部字符串的指针，句柄销毁后失效；句柄非法时返回 `""`
 */
LOGGING_API const char* origin_logger_name(const LoggerSt* logger);

/**
 * @brief 设置 logger 最低输出级别（原子写，可与写日志并发）。
 *
 * @param logger 句柄；为 NULL 时只记错误日志
 * @param level 新级别；非法枚举值被忽略
 */
LOGGING_API void origin_logger_set_level(LoggerSt const* logger, LogLevelC level);

/**
 * @brief 判断 logger 是否记录该级别。
 *
 * @return `OFF` 恒为 false；句柄非法时返回 false
 */
LOGGING_API bool origin_logger_should_log(LoggerSt const* logger, LogLevelC level);

/// @brief 返回 logger 最低输出级别；句柄非法时返回 `LOG_LEVEL_C_OFF`。
LOGGING_API LogLevelC origin_logger_level(LoggerSt const* logger);

/// @brief 设置 logger 的自动 flush 级别阈值；默认 `OFF`。
LOGGING_API void origin_logger_flush_on(LoggerSt const* logger, LogLevelC level);

/// @brief 判断该级别是否需要写后 flush；句柄非法时返回 false。
LOGGING_API bool origin_logger_should_flush(LoggerSt const* logger, LogLevelC level);

/// @brief 返回 logger 的自动 flush 级别阈值；句柄非法时返回 `LOG_LEVEL_C_OFF`。
LOGGING_API LogLevelC origin_logger_flush_level(LoggerSt const* logger);

/**
 * @brief 为 logger 的所有 sink 设置 pattern。
 *
 * @param logger 句柄
 * @param pattern pattern 字符串；为 NULL 或空串时只记错误日志
 */
LOGGING_API void origin_logger_set_pattern(const LoggerSt* logger, const char* pattern);

/**
 * @brief 为 logger 的所有 sink 设置 formatter（各 sink 拿到一份克隆）。
 *
 * @param logger 句柄
 * @param formatter formatter 句柄；所有权仍归调用方，logger 不接管
 * @note 传 NULL 时只记错误日志
 */
LOGGING_API void origin_logger_set_formatter(const LoggerSt* logger, const FormatterSt* formatter);

/**
 * @brief 刷新 logger 的所有 sink。
 *
 * @note 异步 logger 的 flush 是异步的：只投递 flush 任务后立即返回，不等待此前入队
 * 的日志写完；多 worker 下不保证日志已落盘（与 spdlog 异步 logger 语义一致）
 */
LOGGING_API void origin_logger_flush(const LoggerSt* logger);

/**
 * @brief 按 printf 风格格式化并写一条日志。
 *
 * @param logger 句柄
 * @param file 源文件名，可为 NULL
 * @param line 源文件行号
 * @param func 函数名，可为 NULL
 * @param level 日志级别；非法枚举值时忽略
 * @param format printf 格式串，不能为 NULL
 * @param ... 格式参数
 * @note 级别被过滤时不执行格式化；一般使用 `ORIGIN_LOGGER_*` 宏而不是直接调用
 */
LOGGING_API void origin_logger_log(const LoggerSt* logger,
                                   const char* file,
                                   int line,
                                   const char* func,
                                   LogLevelC level,
                                   const char* format,
                                   ...);
#pragma endregion

#pragma region Sink
/// @brief 创建写 `stdout` 的 sink；失败返回 NULL。
LOGGING_API SinkSt* origin_create_stdout_sink();
/// @brief 创建写 `stderr` 的 sink；失败返回 NULL。
LOGGING_API SinkSt* origin_create_stderr_sink();
/**
 * @brief 创建单文件 sink。
 *
 * @param file 文件路径（UTF-8），不能为 NULL
 * @param overwrite true 覆盖已有内容，false 追加
 * @return 新建句柄；路径解析或打开失败返回 NULL
 */
LOGGING_API SinkSt* origin_create_basic_file_sink(const char* file, bool overwrite);
/**
 * @brief 创建按天滚动的文件 sink。
 *
 * @param file 基准文件路径（UTF-8），不能为 NULL
 * @param hour 每日滚动小时，取值 [0, 23]
 * @param minute 每日滚动分钟，取值 [0, 59]
 * @param max_files 最多保留文件数，取值 [1, 20000]
 * @param overwrite true 覆盖当天已有内容，false 追加
 * @return 新建句柄；参数越界或打开失败返回 NULL
 */
LOGGING_API SinkSt* origin_create_daily_file_sink(
    const char* file, uint32_t hour, uint32_t minute, uint32_t max_files, bool overwrite);
/**
 * @brief 创建按大小滚动的文件 sink。
 *
 * @param file 基准文件路径（UTF-8），不能为 NULL
 * @param max_file_size 单文件最大字节数，不能为 0
 * @param max_files 最多保留文件数，取值 [1, 2000]
 * @param rotate_on_open true 时构造后立即切换到新文件
 * @return 新建句柄；参数非法或打开失败返回 NULL
 */
LOGGING_API SinkSt* origin_create_rotating_file_sink(const char* file,
                                                     uint32_t max_file_size,
                                                     uint32_t max_files,
                                                     bool rotate_on_open);

/**
 * @brief 释放 sink 句柄。
 *
 * @param sink 句柄；传 NULL 时直接返回
 * @note 只释放句柄持有的引用，被 logger 引用的 sink 仍存活
 */
LOGGING_API void origin_destroy_sink(SinkSt* sink);

/// @brief 设置 sink 自身最低输出级别；默认 `TRACE`（不过滤）。
LOGGING_API void origin_sink_set_level(const SinkSt* sink, LogLevelC level);

/// @brief 判断 sink 是否写出该级别；句柄非法时返回 false。
LOGGING_API bool origin_sink_should_log(const SinkSt* sink, LogLevelC level);

/// @brief 返回 sink 最低输出级别；句柄非法时返回 `LOG_LEVEL_C_OFF`。
LOGGING_API LogLevelC origin_sink_level(const SinkSt* sink);

/// @brief 设置 sink 的 pattern；pattern 为 NULL 或空串时只记错误日志。
LOGGING_API void origin_sink_set_pattern(const SinkSt* sink, const char* pattern);

/// @brief 设置 sink 的 formatter（内部克隆一份）；formatter 所有权仍归调用方。
LOGGING_API void origin_sink_set_formatter(const SinkSt* sink, const FormatterSt* formatter);
#pragma endregion

#pragma region Formatter
/**
 * @brief 创建 pattern formatter。
 *
 * @param pattern 非空 pattern；传 NULL 时使用 `PatternFormatter` 的默认格式
 * @return 新建句柄；pattern 非法（如空串）或创建失败返回 NULL
 */
LOGGING_API FormatterSt* origin_create_pattern_formatter(const char* pattern);
/**
 * @brief 释放 formatter 句柄。
 *
 * @param formatter 句柄；传 NULL 时直接返回
 */
LOGGING_API void origin_destroy_formatter(FormatterSt* formatter);
#pragma endregion

#pragma region Task pool
/**
 * @brief 创建 task pool。
 *
 * @param capacity 队列槽位数，取值 [1, 262144]
 * @param thread_cnt worker 线程数，取值 [1, 64]
 * @return 新建句柄；参数非法或创建失败返回 NULL
 */
LOGGING_API TaskPoolSt* origin_create_task_pool(uint32_t capacity, uint32_t thread_cnt);
/**
 * @brief 用默认参数（容量 8192、worker 数 1）创建 task pool。
 *
 * @return 新建句柄；创建失败返回 NULL
 */
LOGGING_API TaskPoolSt* origin_create_task_pool_default();
/**
 * @brief 释放 task pool 句柄。
 *
 * @param task_pool 句柄；传 NULL 时直接返回
 * @note 释放后异步 logger 会回退为同步写
 */
LOGGING_API void origin_destroy_task_pool(TaskPoolSt* task_pool);
#pragma endregion

#pragma region Root logger
/**
 * @brief 返回 root logger 的新句柄。
 *
 * @return 句柄，需要 `origin_destroy_logger()` 释放；root logger 已被移除时返回 NULL
 */
LOGGING_API LoggerSt* origin_logging_root_logger();
/**
 * @brief 设置 root logger。
 *
 * @param logger 句柄；为 NULL 时只记错误日志
 * @note 传入的 logger 会按名称注册并成为 root
 */
LOGGING_API void origin_logging_set_root_logger(const LoggerSt* logger);

/// @brief 设置 root logger 最低输出级别；root 已被移除时只记错误日志。
LOGGING_API void origin_logging_set_level(LogLevelC level);
/// @brief 判断 root logger 是否记录该级别；root 为空时返回 false。
LOGGING_API bool origin_logging_should_log(LogLevelC level);
/// @brief 返回 root logger 最低输出级别；root 为空时返回 `LOG_LEVEL_C_OFF`。
LOGGING_API LogLevelC origin_logging_level();

/// @brief 设置 root logger 的自动 flush 级别阈值。
LOGGING_API void origin_logging_flush_on(LogLevelC level);
/// @brief 判断 root logger 对该级别是否写后 flush；root 为空时返回 false。
LOGGING_API bool origin_logging_should_flush(LogLevelC level);
/// @brief 返回 root logger 的自动 flush 级别阈值；root 为空时返回 `LOG_LEVEL_C_OFF`。
LOGGING_API LogLevelC origin_logging_flush_level();

/// @brief 设置 root logger 所有 sink 的 pattern；pattern 为 NULL 或空串时只记错误日志。
LOGGING_API void origin_logging_set_pattern(const char* pattern);
/// @brief 设置 root logger 所有 sink 的 formatter（内部克隆）；所有权仍归调用方。
LOGGING_API void origin_logging_set_formatter(const FormatterSt* formatter);

/// @brief 刷新 root logger 的所有 sink；异步 logger 只投递 flush 任务，不等待此前日志落盘（与
/// spdlog 语义一致）。
LOGGING_API void origin_logging_flush();
/**
 * @brief 通过 root logger 写一条 printf 风格日志。
 *
 * @param file 源文件名，可为 NULL
 * @param line 源文件行号
 * @param func 函数名，可为 NULL
 * @param level 日志级别
 * @param format printf 格式串，不能为 NULL
 * @note 一般使用 `ORIGIN_LOGGING_*` 宏而不是直接调用
 */
LOGGING_API void origin_logging_log(
    const char* file, int line, const char* func, LogLevelC level, const char* format, ...);
#pragma endregion

#pragma region Registry
/**
 * @brief 按名称注册 logger。
 *
 * @param logger 句柄；为 NULL 时返回 false
 * @return 注册成功为 true；同名已存在时返回 false
 */
LOGGING_API bool origin_logging_register_logger(const LoggerSt* logger);
/**
 * @brief 按名称注册 logger，同名时替换。
 *
 * @param logger 句柄；为 NULL 时只记错误日志
 */
LOGGING_API void origin_logging_register_or_replace_logger(const LoggerSt* logger);
/**
 * @brief 按名称移除 logger。
 *
 * @param name 名称；为 NULL 时直接返回。移除的是 root logger 时 root 被置空
 */
LOGGING_API void origin_logging_remove_logger(const char* name);
/// @brief 移除全部 logger，并把 root logger 置空。
LOGGING_API void origin_logging_remove_all();
/**
 * @brief 按名称查找 logger。
 *
 * @return 新句柄，需要 `origin_destroy_logger()` 释放；不存在时返回 NULL
 */
LOGGING_API LoggerSt* origin_logging_get_logger(const char* name);
/// @brief 判断指定名称的 logger 是否已注册；name 为 NULL 时返回 false。
LOGGING_API bool origin_logging_is_logger_exists(const char* name);

/**
 * @brief 设置全局 root task pool。
 *
 * @param task_pool 句柄；所有权不转移，调用方仍需用 `origin_destroy_task_pool()` 释放
 * @return 成功为 true；传 NULL 或已存在 root task pool 时为 false
 */
LOGGING_API bool origin_logging_set_root_task_pool(const TaskPoolSt* task_pool);
/**
 * @brief 返回全局 root task pool 的新句柄。
 *
 * @return 句柄，需要 `origin_destroy_task_pool()` 释放；未设置时返回 NULL
 */
LOGGING_API TaskPoolSt* origin_logging_root_task_pool();
#pragma endregion

#pragma region Logging manager
/**
 * @brief 应用全局配置并注册 logger。
 *
 * @param logger 句柄；为 NULL 时只记错误日志
 * @param auto_register true 时同时按名称注册（同名替换）
 */
LOGGING_API void origin_logging_initialize_logger(LoggerSt const* logger, bool auto_register);
/// @brief 设置全局级别并应用到所有已注册 logger。
LOGGING_API void origin_logging_set_level_all(LogLevelC level);
/// @brief 设置全局自动 flush 级别并应用到所有已注册 logger。
LOGGING_API void origin_logging_flush_on_all(LogLevelC level);
/// @brief 设置全局 pattern 并应用到所有已注册 logger；pattern 为 NULL 或空串时忽略。
LOGGING_API void origin_logging_set_pattern_all(const char* pattern);
/// @brief 设置全局 formatter 并应用到所有已注册 logger（内部克隆）。
LOGGING_API void origin_logging_set_formatter_all(FormatterSt const* formatter);
/// @brief 刷新所有已注册 logger 的 sink。
LOGGING_API void origin_logging_flush_all();
/**
 * @brief 关闭日志模块：移除全部 logger 并释放 root task pool。
 *
 * @note 之后 root logger 为空；需重新设置才能继续写日志
 */
LOGGING_API void origin_logging_shutdown();
#pragma endregion

#ifdef __cplusplus
}
#endif  // __cplusplus

// 通过 root logger 写日志的便捷宏：自动填充 __FILE__ / __LINE__ / __FUNCTION__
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

// 通过指定 logger 写日志的便捷宏：自动填充 __FILE__ / __LINE__ / __FUNCTION__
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
