/**
 * @file base_test_sink.hpp
 * @brief base_test_sink 测试。
 */
#ifndef LOGGING_TEST_BASE_TEST_SINK_H
#define LOGGING_TEST_BASE_TEST_SINK_H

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

namespace logging_test {
using origin::logging::Formatter;
using origin::logging::LogLevel;
using origin::logging::LogMsg;
using origin::logging::PatternFormatter;
using origin::logging::Sink;

class BaseTestSink : public Sink {
public:
    BaseTestSink() = default;
    ~BaseTestSink() override;

    void log(const LogMsg& log_msg) override;
    void flush() override;

    void set_pattern(std::string_view pattern) override;
    void set_formatter(std::unique_ptr<Formatter> formatter) override;

    [[nodiscard]] bool should_log(LogLevel level) const override;
    void set_level(LogLevel level) override;
    [[nodiscard]] LogLevel level() const override;
    [[nodiscard]] std::string_view param_string() const override;

    void enable_debug_info(bool enable);
    void clear();

protected:
    explicit BaseTestSink(std::string_view parameter);
    virtual void log_it(const LogMsg& log_msg) = 0;
    virtual void flush_it() = 0;
    virtual void clear_it() = 0;

protected:
    std::atomic<LogLevel> level_{LogLevel::Trace};  // 与生产实现保持一致：默认不过滤
    std::unique_ptr<Formatter> formatter_{std::make_unique<PatternFormatter>()};
    std::mutex sink_mtx_;
    std::string param_str_{"unknown"};
    bool enable_debug_info_{false};
};
}  // namespace logging_test

#endif  // LOGGING_TEST_BASE_TEST_SINK_H
