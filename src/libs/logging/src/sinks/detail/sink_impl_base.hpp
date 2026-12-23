/**
 * @file sink_impl_base.hpp
 * @brief sink_impl_base 声明。
 */

#ifndef ORIGIN_LOGGING_SINKS_DETAIL_BASE_SINK_IMPL_HPP
#define ORIGIN_LOGGING_SINKS_DETAIL_BASE_SINK_IMPL_HPP
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging::detail {
class SinkImplBase : public Sink {
public:
    SinkImplBase() = default;
    ~SinkImplBase() override = default;
    explicit SinkImplBase(std::string_view param_string);

    void log(const LogMsg& log_msg) override;
    void flush() override;

    void set_pattern(std::string_view pattern) override;
    void set_formatter(std::unique_ptr<Formatter> formatter) override;

    [[nodiscard]] bool should_log(LogLevel level) const override;
    void set_level(LogLevel level) override;
    [[nodiscard]] LogLevel level() const override;

    [[nodiscard]] std::string_view param_string() const override;

protected:
    virtual void log_it(const LogMsg& log_msg) = 0;
    virtual void flush_it() = 0;

    std::atomic<LogLevel> level_{LogLevel::Trace};  // 默认不按级别过滤，由 logger 决定
    std::unique_ptr<Formatter> formatter_{std::make_unique<PatternFormatter>()};
    mutable std::mutex sink_mtx_;
    const std::string param_str_{"unknown"};

private:
    // Sink 位于日志链路末端，不能再把异常抛回调用方；失败信息用强制日志输出，
    // 避免被 origin::debug::DebugLogger::instance().set_level(origin::debug::Level::Off) 过滤掉。
    void report_error(const char* action, const char* detail) const noexcept;
};
}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_SINKS_DETAIL_BASE_SINK_IMPL_HPP
