/**
 * @file base_test_sink.cpp
 * @brief base_test_sink 测试。
 */
#include "detail/mock_sinks/base_test_sink.hpp"

#include <atomic>
#include <memory>
#include <mutex>
#include <string_view>
#include <utility>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_msg.hpp"

namespace logging_test {
using namespace origin::logging;

BaseTestSink::~BaseTestSink()
{
    ORIGIN_DEBUG_DBG("Release Sink. {}", param_str_);
}

BaseTestSink::BaseTestSink(const std::string_view parameter) : param_str_(parameter) {}

void BaseTestSink::log(const LogMsg& log_msg)
{
    std::lock_guard const lock(sink_mtx_);
    log_it(log_msg);
}

void BaseTestSink::flush()
{
    std::lock_guard const lock(sink_mtx_);
    flush_it();
}

bool BaseTestSink::should_log(const LogLevel level) const
{
    if (level == LogLevel::Off) {
        return false;
    }
    return level >= level_.load(std::memory_order_relaxed);
}

void BaseTestSink::set_level(const LogLevel level)
{
    level_.store(level, std::memory_order_relaxed);
};

LogLevel BaseTestSink::level() const
{
    return level_.load(std::memory_order_relaxed);
}

void BaseTestSink::set_pattern(const std::string_view pattern)
{
    set_formatter(std::make_unique<PatternFormatter>(pattern));
}

void BaseTestSink::set_formatter(std::unique_ptr<Formatter> formatter)
{
    std::lock_guard const lock(sink_mtx_);
    formatter_ = std::move(formatter);
}

std::string_view BaseTestSink::param_string() const
{
    return param_str_;
}

void BaseTestSink::enable_debug_info(bool enable)
{
    enable_debug_info_ = enable;
}

void BaseTestSink::clear()
{
    std::lock_guard<std::mutex> const lock(sink_mtx_);
    clear_it();
}

}  // namespace logging_test
