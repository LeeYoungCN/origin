/**
 * @file debug_logger.hpp
 * @brief 调试日志 C++ 接口。
 */
#ifndef COMMON_DEBUG_DEBUG_LOGGER_HPP
#define COMMON_DEBUG_DEBUG_LOGGER_HPP

#include <format>
#include <memory>
#include <string>
#include <utility>

#include "origin/common/common_api.h"
#include "origin/common/debug/debug_levels.h"
#include "origin/common/macros/warnings.h"

namespace origin::debug {

/**
 * @enum Level
 * @brief 调试日志级别，数值与 C 接口 `OriginDebugLevel` 一致。
 */
enum class Level : int {
    Trace = ORIGIN_DEBUG_LEVEL_VALUE_TRACE,
    Debug = ORIGIN_DEBUG_LEVEL_VALUE_DEBUG,
    Info = ORIGIN_DEBUG_LEVEL_VALUE_INFO,
    Warn = ORIGIN_DEBUG_LEVEL_VALUE_WARN,
    Error = ORIGIN_DEBUG_LEVEL_VALUE_ERROR,
    Fatal = ORIGIN_DEBUG_LEVEL_VALUE_FATAL,
    Off = ORIGIN_DEBUG_LEVEL_VALUE_OFF
};

/**
 * @enum Output
 * @brief 调试日志输出目标，数值与 C 接口 `OriginDebugOutput` 一致。
 */
enum class Output : int {
    Stdout = 0,  // 所有级别写 stdout（默认行为）
    Stderr = 1,  // 所有级别写 stderr
    File   = 2   // 所有级别写 UTF-8 路径指定的文件
};

/**
 * @class DebugLogger
 * @brief 进程级调试日志单例。
 *
 * `instance()` 实现位于 `origin_common` 共享库中，各动态库与主程序共享同一实例，
 * `set_level()` 与 `set_output()` 对本进程内所有调用方生效。
 */
class COMMON_API DebugLogger {
public:
    static DebugLogger& instance();

    DebugLogger(const DebugLogger&) = delete;
    DebugLogger& operator=(const DebugLogger&) = delete;

    [[nodiscard]] Level get_level() const;

    void set_level(Level level);

    [[nodiscard]] bool should_log(Level level) const;

    /**
     * @brief 设置输出目标；失败时保持原输出不变。
     *
     * `Stdout` / `Stderr` 忽略 `utf8_path` 与 `overwrite`；
     * `File` 要求 `utf8_path` 为非空合法 UTF-8 路径，`overwrite=false` 追加，
     * `true` 截断覆盖。
     */
    [[nodiscard]] bool set_output(Output output,
                                  const std::string& utf8_path = {},
                                  bool overwrite = false);

    void log(const char* file, int line, const char* func, Level level, const std::string& message);

    template <typename... Args>
    void log(const char* file,
             int line,
             const char* func,
             Level level,
             std::format_string<Args...> format,
             Args&&... args)
    {
        if (should_log(level)) {
            log(file, line, func, level, std::format(format, std::forward<Args>(args)...));
        }
    }

private:
    DebugLogger();
    ~DebugLogger();

    class Impl;
    ORIGIN_WARNINGS_PUSH
    ORIGIN_WARNINGS_DISABLE_4251
    std::unique_ptr<Impl> p_impl_;
    ORIGIN_WARNINGS_POP
};
}  // namespace origin::debug

// 调试日志 C++ 便捷宏：std::format 风格，格式串并入可变参数以兼容 C++20 及以后标准。
#define ORIGIN_DEBUG_NOOP (static_cast<void>(0))

// 获取进程级调试日志单例的便捷入口。
#define ORIGIN_DEBUG_LOGGER() (origin::debug::DebugLogger::instance())

#define ORIGIN_DEBUG_LOGGER_LOG(level, ...)                    \
    do {                                                       \
        origin::debug::DebugLogger::instance().log(            \
            __FILE__, __LINE__, __func__, level, __VA_ARGS__); \
    } while (0)

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_TRACE
#define ORIGIN_DEBUG_TRACE(...) ORIGIN_DEBUG_LOGGER_LOG(origin::debug::Level::Trace, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_TRACE(...) ORIGIN_DEBUG_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_DEBUG
#define ORIGIN_DEBUG_DBG(...) ORIGIN_DEBUG_LOGGER_LOG(origin::debug::Level::Debug, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_DBG(...) ORIGIN_DEBUG_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_INFO
#define ORIGIN_DEBUG_INFO(...) ORIGIN_DEBUG_LOGGER_LOG(origin::debug::Level::Info, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_INFO(...) ORIGIN_DEBUG_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_WARN
#define ORIGIN_DEBUG_WARN(...) ORIGIN_DEBUG_LOGGER_LOG(origin::debug::Level::Warn, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_WARN(...) ORIGIN_DEBUG_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_ERROR
#define ORIGIN_DEBUG_ERROR(...) ORIGIN_DEBUG_LOGGER_LOG(origin::debug::Level::Error, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_ERROR(...) ORIGIN_DEBUG_NOOP;
#endif

#if ORIGIN_DEBUG_LOG_MIN_LEVEL <= ORIGIN_DEBUG_LEVEL_VALUE_FATAL
#define ORIGIN_DEBUG_FATAL(...) ORIGIN_DEBUG_LOGGER_LOG(origin::debug::Level::Fatal, __VA_ARGS__);
#else
#define ORIGIN_DEBUG_FATAL(...) ORIGIN_DEBUG_NOOP;
#endif

#endif  // COMMON_DEBUG_DEBUG_LOGGER_HPP
