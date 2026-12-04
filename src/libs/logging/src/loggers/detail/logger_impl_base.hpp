/**
 * @file logger_impl_base.hpp
 * @brief logger_impl_base 声明。
 */
#ifndef ORIGIN_LOGGING_LOGGERS_DETAIL_LOGGER_IMPL_BASE_HPP
#define ORIGIN_LOGGING_LOGGERS_DETAIL_LOGGER_IMPL_BASE_HPP

#include <atomic>
#include <memory>
#include <string_view>
#include <vector>

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging::detail {
class LoggerImplBase : public Logger {
public:
    LoggerImplBase() = delete;
    ~LoggerImplBase() override = default;

    LoggerImplBase(std::string_view name, const std::shared_ptr<Sink>& sink);

    template <typename It>
    // NOLINTNEXTLINE(performance-unnecessary-value-param): 迭代器按值传递更符合惯例
    LoggerImplBase(std::string_view name, It begin, It end) : _name(name), _sinks(begin, end)
    {
        throw_if_param_invalid();
    }

    [[nodiscard]] std::string_view name() const override;
    [[nodiscard]] const std::vector<std::shared_ptr<Sink>>& sinks() const override;

    void set_level(LogLevel level) override;
    [[nodiscard]] LogLevel level() const override;
    [[nodiscard]] bool should_log(LogLevel level) const override;

    void flush_on(LogLevel level) override;
    [[nodiscard]] LogLevel flush_level() const override;
    [[nodiscard]] bool should_flush(LogLevel level) const override;

    void set_pattern(std::string_view pattern) const override;
    void set_formatter(const std::unique_ptr<Formatter>& formatter) const override;

    void flush() override;

    void backend_log(const LogMsg& logMsg) const;
    void backend_flush() const;

protected:
    void log_unchecked(const LogSource& source, LogLevel level, std::string_view message) override;
    virtual void log_it(const LogMsg& logMsg) = 0;
    virtual void flush_it() = 0;
    void throw_if_param_invalid();

    std::string _name;
    std::vector<std::shared_ptr<Sink>> _sinks;
    std::atomic<LogLevel> _level{LogLevel::Info};
    std::atomic<LogLevel> _flushLevel{LogLevel::Off};
};
}  // namespace origin::logging::detail
#endif  // ORIGIN_LOGGING_LOGGERS_DETAIL_LOGGER_IMPL_BASE_HPP
