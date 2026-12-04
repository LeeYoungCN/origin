/**
 * @file constants.h
 * @brief 日志默认常量。
 */
#ifndef ORIGIN_LOGGING_DETAIL_CONSTANTS_DEF_H
#define ORIGIN_LOGGING_DETAIL_CONSTANTS_DEF_H

// 本文件必须保持“纯宏 + C 可编译”：会被 C 头 logging_c.h 直接包含，
// 不能用 inline constexpr、sizeof 或 C++ 语法。需要在此基础上做编译期校验时，
// 放到 C++ 源文件里（如 task_pool.cpp 的 static_assert）。

/* 内置 root logger 的名称；Registry 构造时用它注册默认 logger */
#define LOGGING_ROOT_LOGGER_NAME "__root_logger__"
#define PATTERN_FORMATTER_DEFAULT_PATTERN \
    "[%d][%l][%s:%#]: %v"  // 默认日志格式: [时间戳][等级缩写][文件名:行号]: 日志内容

/* DailyFileSink：默认滚动时间与文件保留数量（文件数上限 20000） */
#define DAILY_FILE_SINK_DEFAULT_ROTATION_HOUR   (0)      // 默认滚动时间每天00:00
#define DAILY_FILE_SINK_DEFAULT_ROTATION_MINUTE (0)      // 默认滚动时间每天00:00
#define DAILY_FILE_SINK_DEFAULT_MAX_FILES       (30)     // 默认最大保留30天日志文件
#define DAILY_FILE_SINK_MAX_FILES               (20000)  // 最大保留20000个日志文件

/* RotatingFileSink：单文件大小、保留数量与文件索引范围 [1, 20000] */
#define ROTATING_FILE_SINK_DEFAULT_MAX_FILE_SIZE (10 * 1024 * 1024)  // 默认日志文件大小10MB
#define ROTATING_FILE_SINK_DEFAULT_MAX_FILES     (100)               // 默认最大保留100个日志文件
#define ROTATING_FILE_SINK_MAX_FILES             (2000)              // 最大保留2000个日志文件
#define ROTATING_FILE_SINK_MIN_INDEX             (1)                 // 日志文件索引号 [1, 20000]
#define ROTATING_FILE_SINK_MAX_INDEX             (20000)             // 日志文件索引号 [1, 20000]

/* TaskPool：队列槽位数、worker 数及各自上限；容量上限还受内存预算约束 */
#define TASK_POOL_DEFAULT_CAPACITY        (8192u)      // 默认槽位数（x64 下约 1.2MB）
#define TASK_POOL_DEFAULT_THREAD_CNT      (1u)         // 默认 worker 数；单消费者按 FIFO
#define TASK_POOL_MAX_CAPACITY            (1u << 18)   // 槽位上限；乘积受下条预算约束
#define TASK_POOL_MAX_THREAD_CNT          (64u)        // worker 数上限
#define TASK_POOL_MAX_QUEUE_MEMORY_BUDGET (96u << 20)  // 槽位内存预算 96MiB（上限约 37MB）

/* 级别全名，用于默认 pattern 的 %L 占位符 */
#define LOG_LEVEL_FULL_NAME_TRACE "TRACE"
#define LOG_LEVEL_FULL_NAME_DEBUG "DEBUG"
#define LOG_LEVEL_FULL_NAME_INFO  "INFO"
#define LOG_LEVEL_FULL_NAME_WARN  "WARN"
#define LOG_LEVEL_FULL_NAME_ERROR "ERROR"
#define LOG_LEVEL_FULL_NAME_FATAL "FATAL"
#define LOG_LEVEL_FULL_NAME_OFF   "OFF"

/* 级别缩写，用于默认 pattern 的 %l 占位符 */
#define LOG_LEVEL_ABBR_NAME_TRACE "T"
#define LOG_LEVEL_ABBR_NAME_DEBUG "D"
#define LOG_LEVEL_ABBR_NAME_INFO  "I"
#define LOG_LEVEL_ABBR_NAME_WARN  "W"
#define LOG_LEVEL_ABBR_NAME_ERROR "E"
#define LOG_LEVEL_ABBR_NAME_FATAL "F"
#define LOG_LEVEL_ABBR_NAME_OFF   "O"

/* 级别数值，顺序即比较语义：值越大级别越高；C 头 logging_c.h 的 LogLevelC 依赖它 */
#define LOG_LEVEL_VALUE_TRACE (0)
#define LOG_LEVEL_VALUE_DEBUG (1)
#define LOG_LEVEL_VALUE_INFO  (2)
#define LOG_LEVEL_VALUE_WARN  (3)
#define LOG_LEVEL_VALUE_ERROR (4)
#define LOG_LEVEL_VALUE_FATAL (5)
#define LOG_LEVEL_VALUE_OFF   (6)

#endif  //  ORIGIN_LOGGING_DETAIL_CONSTANTS_DEF_H
