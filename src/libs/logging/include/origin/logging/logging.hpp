/**
 * @file logging.hpp
 * @brief 日志组件公共入口。
 */
#ifndef ORIGIN_LOGGING_LOGGING_HPP
#define ORIGIN_LOGGING_LOGGING_HPP

#include <cstdint>
#include <format>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/async_logger.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
class TaskPool;

/**
 * @brief 构造 logger 并原地创建新 sink（不注册到 Registry）。
 *
 * @tparam LoggerType logger 类型，如 `SyncLogger` / `AsyncLogger`
 * @tparam SinkType sink 类型，如 `StdoutSink` / `RotatingFileSink`
 * @tparam SinkArgs sink 构造参数
 * @param name logger 名称，不能为空
 * @param sink_args 转发给 `SinkType` 构造函数
 * @return 新建的 logger；名称或 sink 参数非法时抛出对应异常
 */
template <typename LoggerType, typename SinkType, typename... SinkArgs>
std::shared_ptr<LoggerType> create_logger(std::string_view name, SinkArgs&&... sink_args)
{
    return std::make_shared<LoggerType>(
        name, std::make_shared<SinkType>(std::forward<SinkArgs>(sink_args)...));
}

/**
 * @brief 用已有 sink 构造 logger（不注册到 Registry）。
 *
 * @tparam LoggerType logger 类型
 * @param name logger 名称，不能为空
 * @param sink 共享的 sink，不能为空
 * @return 新建的 logger
 */
template <typename LoggerType>
std::shared_ptr<LoggerType> create_logger(std::string_view name, const std::shared_ptr<Sink>& sink)
{
    return std::make_shared<LoggerType>(name, sink);
}

/**
 * @brief 用多个已有 sink 构造 logger（不注册到 Registry）。
 *
 * @tparam LoggerType logger 类型
 * @param name logger 名称，不能为空
 * @param sinks sink 列表，不能为空且不能含空指针
 * @return 新建的 logger
 */
template <typename LoggerType>
std::shared_ptr<LoggerType> create_logger(std::string_view name,
                                          std::initializer_list<std::shared_ptr<Sink>> sinks)
{
    return std::make_shared<LoggerType>(name, sinks);
}

/**
 * @brief 用指定 task pool 构造异步 logger（不注册到 Registry）。
 *
 * @param name logger 名称，不能为空
 * @param sink 目标 sink，不能为空
 * @param pool 执行写出的任务池；不能为空或已过期
 * @return 新建的 `AsyncLogger`
 */
std::shared_ptr<Logger> create_async_logger(std::string_view name,
                                            const std::shared_ptr<Sink>& sink,
                                            const std::weak_ptr<TaskPool>& pool);

/**
 * @brief 用多个 sink 和指定 task pool 构造异步 logger（不注册到 Registry）。
 *
 * @param name logger 名称，不能为空
 * @param sinks sink 列表，不能为空且不能含空指针
 * @param pool 执行写出的任务池；不能为空或已过期
 * @return 新建的 `AsyncLogger`
 */
std::shared_ptr<Logger> create_async_logger(std::string_view name,
                                            std::initializer_list<std::shared_ptr<Sink>> sinks,
                                            const std::weak_ptr<TaskPool>& pool);

/**
 * @brief 构造 sink（不注册、不挂到 logger）。
 *
 * @tparam SinkType sink 类型
 * @tparam SinkArgs sink 构造参数
 * @param sink_args 转发给 `SinkType` 构造函数
 * @return 新建的 sink
 */
template <typename SinkType, typename... SinkArgs>
std::shared_ptr<SinkType> create_sink(SinkArgs&&... sink_args)
{
    return std::make_shared<SinkType>(std::forward<SinkArgs>(sink_args)...);
}

/**
 * @brief 构造 formatter。
 *
 * @tparam FormatterType formatter 类型，如 `PatternFormatter`
 * @tparam FormatterArgs formatter 构造参数
 * @param formatter_args 转发给 `FormatterType` 构造函数
 * @return 新建的 formatter
 */
template <typename FormatterType, typename... FormatterArgs>
std::unique_ptr<Formatter> create_formatter(FormatterArgs&&... formatter_args)
{
    return std::make_unique<FormatterType>(std::forward<FormatterArgs>(formatter_args)...);
}

/**
 * @brief 用默认参数创建 task pool。
 *
 * 默认容量 `TASK_POOL_DEFAULT_CAPACITY`（8192）、worker 数
 * `TASK_POOL_DEFAULT_THREAD_CNT`（1，单消费者 FIFO）。
 *
 * @return 新建的 task pool；仍需 `set_root_task_pool()` 才会被无参异步 logger 使用
 */
LOGGING_API std::shared_ptr<TaskPool> create_task_pool();

/**
 * @brief 创建 task pool。
 *
 * @param capacity 队列槽位数，取值 [1, `TASK_POOL_MAX_CAPACITY`]
 * @param thread_cnt worker 线程数，取值 [1, `TASK_POOL_MAX_THREAD_CNT`]
 * @return 新建的 task pool
 * @note 参数为 0 抛 `std::invalid_argument`；超过上限抛 `std::out_of_range`；
 * 容量上限还受 `TASK_POOL_MAX_QUEUE_MEMORY_BUDGET` 的内存预算约束（编译期检查）
 */
LOGGING_API std::shared_ptr<TaskPool> create_task_pool(uint32_t capacity, uint32_t thread_cnt);

#pragma region Root logger
/**
 * @brief 返回 root logger。
 *
 * 默认是写 `std::cout` 的 `SyncLogger`，名称为 `LOGGING_ROOT_LOGGER_NAME`；
 * 被 `remove_all()` / `remove_logger()` 移除后返回空指针。
 */
LOGGING_API std::shared_ptr<Logger> root_logger();

/**
 * @brief 设置 root logger。
 *
 * @param logger 新 logger；会按名称注册（同名替换），并成为 root
 * @note 传空指针时只记错误日志、不修改
 */
LOGGING_API void set_root_logger(std::shared_ptr<Logger> logger);

/**
 * @brief 设置 root logger 的最低输出级别。
 *
 * @note root logger 已被移除时抛 `std::runtime_error`
 */
LOGGING_API void set_level(LogLevel level);

/// @brief 返回 root logger 的最低输出级别。
LOGGING_API LogLevel level();

/// @brief 判断 root logger 是否记录该级别。
LOGGING_API bool should_log(LogLevel level);

/// @brief 设置 root logger 的自动 flush 级别阈值。
LOGGING_API void flush_on(LogLevel level);

/// @brief 返回 root logger 的自动 flush 级别阈值。
LOGGING_API LogLevel flush_level();

/// @brief 判断 root logger 对该级别是否写后 flush。
LOGGING_API bool should_flush(LogLevel level);

/// @brief 设置 root logger 所有 sink 的 pattern；pattern 为空时抛 `std::invalid_argument`。
LOGGING_API void set_pattern(std::string_view pattern);

/// @brief 设置 root logger 所有 sink 的 formatter；传空指针时只记错误日志。
LOGGING_API void set_formatter(const std::unique_ptr<Formatter>& formatter);

/**
 * @brief 刷新 root logger 的所有 sink。
 *
 * @note 异步 logger 的 `flush()` 是异步的：只投递 flush 任务后立即返回，不等待此前
 * 入队的日志写完；多 worker 下不保证日志已落盘（与 spdlog 异步 logger 语义一致）
 */
LOGGING_API void flush();

/**
 * @name 全局便捷日志函数
 *
 * 直接转发到 `root_logger()`。每个级别提供“带源码位置 + format”“format”
 * “string_view”“string_view + 源码位置”四种重载。
 *
 * @note 非模板版本必须 inline，否则每个包含本头文件的翻译单元都会生成强符号，
 * 链接时出现 LNK2005
 * @note 根 logger 被移除后调用会解引用空指针（当前未做保护）
 * @{
 */
inline void log(LogLevel level, std::string_view message)
{
    root_logger()->log(level, message);
}

inline void log(const LogSource& source, LogLevel level, std::string_view message)
{
    root_logger()->log(source, level, message);
}

template <typename... Args>
void log(LogLevel level, std::format_string<Args...> format, Args&&... args)
{
    root_logger()->log(level, format, std::forward<Args>(args)...);
}

template <typename... Args>
void log(const LogSource& source,
         LogLevel level,
         std::format_string<Args...> format,
         Args&&... args)
{
    root_logger()->log(source, level, format, std::forward<Args>(args)...);
}

inline void trace(std::string_view message)
{
    root_logger()->trace(message);
}

inline void trace(const LogSource& source, std::string_view message)
{
    root_logger()->trace(source, message);
}

template <typename... Args>
void trace(std::format_string<Args...> format, Args&&... args)
{
    root_logger()->trace(format, std::forward<Args>(args)...);
}

template <typename... Args>
void trace(const LogSource& source, std::format_string<Args...> format, Args&&... args)
{
    root_logger()->trace(source, format, std::forward<Args>(args)...);
}

inline void debug(std::string_view message)
{
    root_logger()->debug(message);
}

inline void debug(const LogSource& source, std::string_view message)
{
    root_logger()->debug(source, message);
}

template <typename... Args>
void debug(std::format_string<Args...> format, Args&&... args)
{
    root_logger()->debug(format, std::forward<Args>(args)...);
}

template <typename... Args>
void debug(const LogSource& source, std::format_string<Args...> format, Args&&... args)
{
    root_logger()->debug(source, format, std::forward<Args>(args)...);
}

inline void info(std::string_view message)
{
    root_logger()->info(message);
}

inline void info(const LogSource& source, std::string_view message)
{
    root_logger()->info(source, message);
}

template <typename... Args>
void info(std::format_string<Args...> format, Args&&... args)
{
    root_logger()->info(format, std::forward<Args>(args)...);
}

template <typename... Args>
void info(const LogSource& source, std::format_string<Args...> format, Args&&... args)
{
    root_logger()->info(source, format, std::forward<Args>(args)...);
}

inline void warn(std::string_view message)
{
    root_logger()->warn(message);
}

inline void warn(const LogSource& source, std::string_view message)
{
    root_logger()->warn(source, message);
}

template <typename... Args>
void warn(std::format_string<Args...> format, Args&&... args)
{
    root_logger()->warn(format, std::forward<Args>(args)...);
}

template <typename... Args>
void warn(const LogSource& source, std::format_string<Args...> format, Args&&... args)
{
    root_logger()->warn(source, format, std::forward<Args>(args)...);
}

inline void error(std::string_view message)
{
    root_logger()->error(message);
}

inline void error(const LogSource& source, std::string_view message)
{
    root_logger()->error(source, message);
}

template <typename... Args>
void error(std::format_string<Args...> format, Args&&... args)
{
    root_logger()->error(format, std::forward<Args>(args)...);
}

template <typename... Args>
void error(const LogSource& source, std::format_string<Args...> format, Args&&... args)
{
    root_logger()->error(source, format, std::forward<Args>(args)...);
}

inline void fatal(std::string_view message)
{
    root_logger()->fatal(message);
}

inline void fatal(const LogSource& source, std::string_view message)
{
    root_logger()->fatal(source, message);
}

template <typename... Args>
void fatal(std::format_string<Args...> format, Args&&... args)
{
    root_logger()->fatal(format, std::forward<Args>(args)...);
}

template <typename... Args>
void fatal(const LogSource& source, std::format_string<Args...> format, Args&&... args)
{
    root_logger()->fatal(source, format, std::forward<Args>(args)...);
}

/// @}
#pragma endregion

#pragma region logging manager
/**
 * @brief 把全局配置应用到 logger 并注册。
 *
 * 依次设置全局 formatter（clone）、全局级别、全局 flush 级别，然后按名称注册
 * （同名替换）。
 *
 * @param logger 待初始化的 logger；空指针时只记错误日志
 */
LOGGING_API void initialize_logger(const std::shared_ptr<Logger>& logger);

/**
 * @brief 设置全局级别并应用到所有已注册 logger。
 *
 * @param level 新级别；之后新建的 logger 会通过 `initialize_logger` 继承该值
 */
LOGGING_API void set_level_all(LogLevel level);

/// @brief 设置全局自动 flush 级别并应用到所有已注册 logger。
LOGGING_API void flush_on_all(LogLevel level);

/// @brief 设置全局 pattern 并应用到所有已注册 logger；pattern 为空时抛异常。
LOGGING_API void set_pattern_all(std::string_view pattern);

/// @brief 设置全局 formatter 并应用到所有已注册 logger。
LOGGING_API void set_formatter_all(std::unique_ptr<Formatter> formatter);
/**
 * @brief 向所有已注册 logger 各写一条日志。
 *
 * 按每个 logger 自己的级别过滤，返回实际写入的 logger 数量。消息只格式化一次；
 * 若多个 logger 共享同一个 sink，该 sink 会收到多条（每个 logger 各一条）。
 */
LOGGING_API uint32_t log_all(const LogSource& source, LogLevel level, std::string_view message);

/**
 * @brief 按 `std::format` 格式化后向所有已注册 logger 各写一条。
 *
 * @return 实际写入的 logger 数量
 * @note 与 `log_all` 的 string_view 版本不同，这里会先无条件格式化一次
 */
template <typename... Args>
uint32_t log_all(const LogSource& source,
                 LogLevel level,
                 std::format_string<Args...> format,
                 Args&&... args)
{
    const std::string text = std::format(format, std::forward<Args>(args)...);
    return log_all(source, level, std::string_view(text));
}

/// @brief 刷新所有已注册 logger 的 sink。
LOGGING_API void flush_all();

/**
 * @brief 对每个已注册 logger 执行回调。
 *
 * @param fun 回调；空函数对象时只记错误日志
 * @note 回调在锁外执行（基于 snapshot），回调内可以安全操作 Registry
 */
LOGGING_API void apply_all(const std::function<void(const std::shared_ptr<Logger>&)>& fun);

/**
 * @brief 关闭日志模块：移除全部 logger 并释放 root task pool。
 *
 * @note 之后 root logger 为空，root 相关便捷函数会抛异常或解引用空指针
 */
LOGGING_API void shutdown();
#pragma endregion

#pragma region registry
/**
 * @brief 按名称注册 logger。
 *
 * @param logger 待注册 logger
 * @return 注册成功为 true；名称为空、已存在或 logger 为空指针时为 false
 */
LOGGING_API bool register_logger(std::shared_ptr<Logger> logger);

/**
 * @brief 按名称注册 logger，同名时直接替换。
 *
 * @param logger 待注册 logger；空指针时只记错误日志
 */
LOGGING_API void register_or_replace_logger(std::shared_ptr<Logger> logger);

/**
 * @brief 按名称移除 logger。
 *
 * @param name logger 名称；移除的是 root logger 时 root 变为空指针
 */
LOGGING_API void remove_logger(std::string_view name);

/// @brief 移除全部 logger，并把 root logger 置空。
LOGGING_API void remove_all();

/**
 * @brief 按名称查找 logger。
 *
 * @return 找到时返回共享指针，否则返回空指针
 */
LOGGING_API std::shared_ptr<Logger> get_logger(std::string_view name);

/// @brief 判断指定名称的 logger 是否已注册。
LOGGING_API bool is_logger_exists(std::string_view name);

/// @brief 返回当前所有已注册 logger 的快照（锁外遍历，不影响 Registry）。
LOGGING_API std::vector<std::shared_ptr<Logger>> snapshot_loggers();

/**
 * @brief 设置全局 root task pool，供无 pool 参数的异步 logger 使用。
 *
 * @param task_pool 任务池，不能为空
 * @return 设置成功为 true；为空指针或已存在 root task pool 时为 false（需先 `shutdown`）
 */
LOGGING_API bool set_root_task_pool(std::shared_ptr<TaskPool> task_pool);

/**
 * @brief 返回全局 root task pool。
 *
 * @return 未设置时返回空指针
 */
LOGGING_API std::shared_ptr<TaskPool> root_task_pool();
#pragma endregion

}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_LOGGING_HPP
