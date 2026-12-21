/**
 * @file logger.hpp
 * @brief 同步 logger 接口与便捷日志方法。
 */
#ifndef ORIGIN_LOGGING_LOGGERS_LOGGER_HPP
#define ORIGIN_LOGGING_LOGGERS_LOGGER_HPP

#include <format>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
class LoggerBase;
/**
 * @brief logger 接口：按级别过滤，把日志分发到一个或多个 sink。
 *
 * 具体写出策略由派生实现决定：`SyncLogger` 在调用线程直接写 sink，
 * `AsyncLogger` 把日志投递给 `TaskPool` 的 worker 线程。
 *
 * 级别与 flush 级别是原子变量，可在运行期并发修改；`log()` 系列先做级别过滤，
 * 只有通过过滤才会构造 `LogMsg` 并格式化，因此被过滤的调用几乎没有格式化开销。
 */
class LOGGING_API Logger {
public:
    Logger() = default;
    virtual ~Logger() = default;

    /// @brief 返回 logger 名称（创建时指定，不可修改）。
    [[nodiscard]] virtual std::string_view name() const = 0;

    /// @brief 返回当前 sink 列表（不含所有权转移，生命周期由 logger 管理）。
    [[nodiscard]] virtual const std::vector<std::shared_ptr<Sink>>& sinks() const = 0;

    /// @brief 设置最低输出级别；默认 `INFO`。
    virtual void set_level(LogLevel level) = 0;

    /// @brief 返回最低输出级别。
    [[nodiscard]] virtual LogLevel level() const = 0;

    /**
     * @brief 判断该级别是否会被记录。
     *
     * @param level 待判断级别
     * @return `OFF` 恒为 false；其余级别 `level >= this->level()` 时为 true
     */
    [[nodiscard]] virtual bool should_log(LogLevel level) const = 0;

    /// @brief 设置“写完后自动 flush”的级别阈值；默认 `OFF`，即不自动 flush。
    virtual void flush_on(LogLevel level) = 0;

    /// @brief 返回自动 flush 的级别阈值。
    [[nodiscard]] virtual LogLevel flush_level() const = 0;

    /**
     * @brief 判断该级别是否需要写后 flush。
     *
     * @return `OFF` 恒为 false；其余级别 `level >= this->flush_level()` 时为 true
     */
    [[nodiscard]] virtual bool should_flush(LogLevel level) const = 0;

    /**
     * @brief 为所有 sink 设置统一的日志格式。
     *
     * @param pattern 传给各 sink `set_pattern` 的 pattern
     * @note 是 const 成员：只修改 sink 状态，不修改 logger 自身；pattern 为空时抛
     * `std::invalid_argument`
     */
    virtual void set_pattern(std::string_view pattern) const = 0;

    /**
     * @brief 为所有 sink 设置 formatter。
     *
     * @param formatter 模板 formatter；每个 sink 各拿到一份 `clone()`
     * @note 传空指针时只记错误日志、不修改 sink
     */
    virtual void set_formatter(const std::unique_ptr<Formatter>& formatter) const = 0;

    /**
     * @brief 刷新所有 sink。
     *
     * @note 同步 logger 在调用线程立即刷新。`AsyncLogger` 的 `flush()` 是异步的：
     * 只向任务队列投递 flush 任务后立即返回，不等待此前入队的日志写完；默认单 worker
     * 按 FIFO 顺序执行，多 worker 下 flush 任务可能越过尚未执行的日志，返回时日志不保证
     * 已落盘（与 spdlog 异步 logger 语义一致）
     */
    virtual void flush() = 0;

#pragma region log function
    /**
     * @brief 记录一条日志（带源码位置）。
     *
     * @param source 源码位置（文件/行号/函数），可用 `LOG_SRC_LOCAL` 自动填充
     * @param level 日志级别
     * @param message 已格式化的日志正文
     * @note 级别被过滤时直接返回，不产生日志对象
     */
    void log(const LogSource& source, const LogLevel level, const std::string_view message)
    {
        if (should_log(level)) {
            log_unchecked(source, level, message);
        }
    }

    /// @brief 记录一条日志（源码位置为空）。
    void log(const LogLevel level, const std::string_view message)
    {
        log(LogSource(), level, message);
    }

    /**
     * @brief 按 `std::format` 格式化后记录（源码位置为空）。
     *
     * @param format 格式串，参数类型在编译期校验
     * @note 只有在 `should_log(level)` 通过后才执行格式化
     */
    template <typename... Args>
    void log(const LogLevel level, std::format_string<Args...> format, Args&&... args)
    {
        log(LogSource(), level, format, std::forward<Args>(args)...);
    }

    /**
     * @brief 按 `std::format` 格式化后记录（带源码位置）。
     *
     * @param source 源码位置
     * @param level 日志级别
     * @param format 格式串，参数类型在编译期校验
     * @note 只有在 `should_log(level)` 通过后才执行格式化
     */
    template <typename... Args>
    void log(const LogSource& source,
             const LogLevel level,
             std::format_string<Args...> format,
             Args&&... args)
    {
        if (should_log(level)) {
            log_unchecked(source, level, std::format(format, std::forward<Args>(args)...));
        }
    }

    /**
     * @name 级别便捷函数
     *
     * 等价于 `log(<level>, ...)`；每组都提供“带源码位置 + format”“format 无位置”
     * “string_view 无位置”“string_view + 源码位置”四种重载。
     * @{
     */
    template <typename... Args>
    void trace(const LogSource& source, std::format_string<Args...> format, Args&&... args)
    {
        log(source, LogLevel::Trace, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void debug(const LogSource& source, std::format_string<Args...> format, Args&&... args)
    {
        log(source, LogLevel::Debug, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void info(const LogSource& source, std::format_string<Args...> format, Args&&... args)
    {
        log(source, LogLevel::Info, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void warn(const LogSource& source, std::format_string<Args...> format, Args&&... args)
    {
        log(source, LogLevel::Warn, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void error(const LogSource& source, std::format_string<Args...> format, Args&&... args)
    {
        log(source, LogLevel::Error, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void fatal(const LogSource& source, std::format_string<Args...> format, Args&&... args)
    {
        log(source, LogLevel::Fatal, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void trace(std::format_string<Args...> format, Args&&... args)
    {
        log(LogSource(), LogLevel::Trace, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void debug(std::format_string<Args...> format, Args&&... args)
    {
        log(LogSource(), LogLevel::Debug, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void info(std::format_string<Args...> format, Args&&... args)
    {
        log(LogSource(), LogLevel::Info, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void warn(std::format_string<Args...> format, Args&&... args)
    {
        log(LogSource(), LogLevel::Warn, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void error(std::format_string<Args...> format, Args&&... args)
    {
        log(LogSource(), LogLevel::Error, format, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void fatal(std::format_string<Args...> format, Args&&... args)
    {
        log(LogSource(), LogLevel::Fatal, format, std::forward<Args>(args)...);
    }

    void trace(const std::string_view message) { log(LogSource(), LogLevel::Trace, message); }

    void debug(const std::string_view message) { log(LogSource(), LogLevel::Debug, message); }

    void info(const std::string_view message) { log(LogSource(), LogLevel::Info, message); }

    void warn(const std::string_view message) { log(LogSource(), LogLevel::Warn, message); }

    void error(const std::string_view message) { log(LogSource(), LogLevel::Error, message); }

    void fatal(const std::string_view message) { log(LogSource(), LogLevel::Fatal, message); }

    void trace(const LogSource& source, const std::string_view message)
    {
        log(source, LogLevel::Trace, message);
    }

    void debug(const LogSource& source, const std::string_view message)
    {
        log(source, LogLevel::Debug, message);
    }

    void info(const LogSource& source, const std::string_view message)
    {
        log(source, LogLevel::Info, message);
    }

    void warn(const LogSource& source, const std::string_view message)
    {
        log(source, LogLevel::Warn, message);
    }

    void error(const LogSource& source, const std::string_view message)
    {
        log(source, LogLevel::Error, message);
    }

    void fatal(const LogSource& source, const std::string_view message)
    {
        log(source, LogLevel::Fatal, message);
    }

    /// @}
#pragma endregion

protected:
    /**
     * @brief 已通过级别过滤的日志入口，由派生类决定同步或异步写出。
     *
     * @param source 源码位置
     * @param level 日志级别
     * @param message 已格式化的日志正文
     */
    virtual void log_unchecked(const LogSource& source,
                               LogLevel level,
                               std::string_view message) = 0;
    friend class LoggerBase;
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_LOGGERS_LOGGER_HPP
