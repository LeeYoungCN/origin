/**
 * @file sink_impl_base.cpp
 * @brief sink_impl_base 实现。
 */
#include "sinks/detail/sink_impl_base.hpp"

#include <atomic>
#include <exception>
#include <memory>
#include <mutex>
#include <string_view>
#include <utility>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"

namespace origin::logging::detail {

SinkImplBase::SinkImplBase(const std::string_view param_string) : param_str_(param_string) {}

void SinkImplBase::log(const LogMsg& log_msg)
{
    std::lock_guard const lock(sink_mtx_);
    try {
        log_it(log_msg);
    } catch (std::exception& ex) {
        report_error("log", ex.what());
    } catch (...) {
        report_error("log", "unknown exception");
    }
}

void SinkImplBase::flush()
{
    std::lock_guard const lock(sink_mtx_);
    try {
        flush_it();
    } catch (std::exception& ex) {
        report_error("flush", ex.what());
    } catch (...) {
        report_error("flush", "unknown exception");
    }
}

void SinkImplBase::report_error(const char* action, const char* detail) const noexcept
{
    try {
        ORIGIN_DEBUG_ERROR("Sink {} failed. [Param]: \"{}\". [Exception]: \"{}\".",
                           action,
                           param_str_,
                           (detail == nullptr ? "unknown" : detail));
    } catch (...) {
        // 错误上报本身不能再抛异常。
    }
}

bool SinkImplBase::should_log(const LogLevel level) const
{
    if (level == LogLevel::Off) {
        return false;
    }
    return level >= level_.load(std::memory_order_relaxed);
}

void SinkImplBase::set_level(const LogLevel level)
{
    level_.store(level, std::memory_order_relaxed);
};

LogLevel SinkImplBase::level() const
{
    return level_.load(std::memory_order_relaxed);
}

void SinkImplBase::set_pattern(const std::string_view pattern)
{
    set_formatter(std::make_unique<PatternFormatter>(pattern));
}

void SinkImplBase::set_formatter(std::unique_ptr<Formatter> formatter)
{
    if (!formatter) {
        ORIGIN_DEBUG_ERROR("Sink set formatter failed.");
        return;
    }
    std::lock_guard const lock(sink_mtx_);
    formatter_ = std::move(formatter);
}

std::string_view SinkImplBase::param_string() const
{
    return param_str_;
}

}  // namespace origin::logging::detail
