/**
 * @file logger_impl_base.cpp
 * @brief logger_impl_base 实现。
 */
#include "loggers/detail/logger_impl_base.hpp"

#include <atomic>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging::detail {
LoggerImplBase::LoggerImplBase(const std::string_view name, const std::shared_ptr<Sink>& sink)
    : name_(name), sinks_({sink})
{
    throw_if_param_invalid();
}

void LoggerImplBase::throw_if_param_invalid()
{
    if (name_.empty()) {
        constexpr auto kLoggerNameEmpty = "Name cannot be empty.";
        ORIGIN_DEBUG_ERROR("Create logger failed. {}", kLoggerNameEmpty);
        throw std::invalid_argument(kLoggerNameEmpty);
    }

    if (sinks_.empty()) {
        constexpr auto kSinksEmpty = "Sinks cannot be empty.";
        ORIGIN_DEBUG_ERROR("Create logger failed. Name: [{}]. {}", name_, kSinksEmpty);
        throw std::invalid_argument(kSinksEmpty);
    }

    for (const auto& sink : sinks_) {
        if (sink == nullptr) {
            constexpr auto kSinkNull = "Sink cannot be nullptr.";
            ORIGIN_DEBUG_ERROR("Create logger failed. Name: [{}]. {}", name_, kSinkNull);
            throw std::invalid_argument(kSinkNull);
        }
    }
}

std::string_view LoggerImplBase::name() const
{
    return name_;
}

const std::vector<std::shared_ptr<Sink>>& LoggerImplBase::sinks() const
{
    return sinks_;
}

void LoggerImplBase::set_level(const LogLevel level)
{
    level_.store(level, std::memory_order_relaxed);
}

LogLevel LoggerImplBase::level() const
{
    return level_.load(std::memory_order_relaxed);
}

bool LoggerImplBase::should_log(const LogLevel level) const
{
    return (level != LogLevel::Off && level >= this->level());
}

void LoggerImplBase::flush_on(const LogLevel level)
{
    flush_level_.store(level, std::memory_order_relaxed);
}

LogLevel LoggerImplBase::flush_level() const
{
    return flush_level_.load(std::memory_order_relaxed);
}

bool LoggerImplBase::should_flush(const LogLevel level) const
{
    return (level != LogLevel::Off && level >= this->flush_level());
}

void LoggerImplBase::set_pattern(const std::string_view pattern) const
{
    set_formatter(std::make_unique<PatternFormatter>(pattern));
}

void LoggerImplBase::set_formatter(const std::unique_ptr<Formatter>& formatter) const
{
    if (formatter == nullptr) {
        ORIGIN_DEBUG_ERROR("Logger set formatter failed. Name: [{}]. formatter nullptr.", name_);
        return;
    }
    for (auto& sink : sinks_) {
        sink->set_formatter(formatter->clone());
    }
}

void LoggerImplBase::log_unchecked(const LogSource& source,
                                   const LogLevel level,
                                   const std::string_view message)
{
    log_it(create_log_msg(source, name(), level, message));
}

void LoggerImplBase::flush()
{
    flush_it();
}

void LoggerImplBase::backend_log(const LogMsg& log_msg) const
{
    for (const auto& sink : sinks_) {
        if (sink->should_log(log_msg.level)) {
            sink->log(log_msg);
        }
    }
    if (should_flush(log_msg.level)) {
        backend_flush();
    }
}

void LoggerImplBase::backend_flush() const
{
    for (const auto& sink : sinks_) {
        sink->flush();
    }
}

}  // namespace origin::logging::detail
