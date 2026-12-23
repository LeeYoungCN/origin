/**
 * @file sink.hpp
 * @brief 日志 sink 接口。
 */
#ifndef ORIGIN_LOGGING_SINKS_SINK_HPP
#define ORIGIN_LOGGING_SINKS_SINK_HPP

#include <memory>
#include <string_view>

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"

namespace origin::logging {
struct LogMsg;
/**
 * @brief 日志输出端接口：决定一条已格式化（或待格式化）的日志最终写到哪里。
 *
 * sink 位于日志链路末端，`log()` / `flush()` 都在调用线程上同步执行。
 * 实现必须在内部消化异常（失败用 `ORIGIN_DEBUG_ERROR` 上报），不得抛回调用方；
 * 内部需要自行保证同一 sink 上的并发安全。
 */
class LOGGING_API Sink {
public:
    Sink() = default;
    virtual ~Sink() = default;

    /**
     * @brief 同步写出的一条日志（格式化 + 写设备都在本调用内完成）。
     *
     * @param log_msg 待输出的日志
     * @note 实现内部捕获并上报异常，不向调用方抛
     */
    virtual void log(const LogMsg& log_msg) = 0;

    /// @brief 把缓冲中的内容落到设备（文件/流）。
    virtual void flush() = 0;

    /**
     * @brief 用 pattern 构造 `PatternFormatter` 并替换当前 formatter。
     *
     * @param pattern pattern 字符串，占位符见 `PatternFormatter`
     * @note pattern 为空时抛 `std::invalid_argument("pattern is empty.")`
     */
    virtual void set_pattern(std::string_view pattern) = 0;

    /**
     * @brief 替换 formatter。
     *
     * @param formatter 新 formatter；传空指针时只记错误日志、不替换
     */
    virtual void set_formatter(std::unique_ptr<Formatter> formatter) = 0;

    /**
     * @brief 判断该级别是否会被写出。
     *
     * @param level 待判断级别
     * @return `OFF` 恒为 false；其余级别 `level >= this->level()` 时为 true
     * @note sink 默认级别为 `TRACE`，即 sink 层不做过滤，最终过滤由 logger 决定
     */
    [[nodiscard]] virtual bool should_log(LogLevel level) const = 0;

    /// @brief 设置 sink 自身的最低输出级别（原子写，可与 `log()` 并发）。
    virtual void set_level(LogLevel level) = 0;

    /// @brief 读取当前最低输出级别。
    [[nodiscard]] virtual LogLevel level() const = 0;

    /// @brief 返回构造时生成的参数描述串，用于错误日志定位。
    [[nodiscard]] virtual std::string_view param_string() const = 0;
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_SINKS_SINK_HPP
