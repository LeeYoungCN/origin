/**
 * @file log_content_buffer_sink.cpp
 * @brief log_content_buffer_sink 测试。
 */
#include "detail/mock_sinks/log_content_buffer_sink.hpp"

#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/log_msg.hpp"

#include "detail/mock_sinks/base_test_sink.hpp"

using namespace origin::logging;
namespace logging_test {
LogContentBufferSink::LogContentBufferSink() : LogContentBufferSink(1024) {}

LogContentBufferSink::LogContentBufferSink(uint32_t capacity)
    : BaseTestSink(std::string("LogContentBufferSink, Capacity: ") + std::to_string(capacity)),
      capacity_(capacity)
{
    buffer_.reserve(capacity_);
}

uint32_t LogContentBufferSink::capacity() const
{
    return capacity_;
}

const std::vector<std::string>& LogContentBufferSink::buffer()
{
    std::lock_guard const lock(sink_mtx_);
    return buffer_;
}

const std::vector<std::string>& LogContentBufferSink::disk()
{
    std::lock_guard<std::mutex> const lock(sink_mtx_);
    return disk_;
}

void LogContentBufferSink::clear_it()
{
    if (enable_debug_info_) {
        ORIGIN_DEBUG_INFO(
            "LogContentBufferSink clear. disk: {}, buffer: {}.", disk_.size(), buffer_.size());
    }
    buffer_.clear();
    disk_.clear();
}

void LogContentBufferSink::log_it(const LogMsg& log_msg)
{
    std::string content;
    formatter_->format(log_msg, content);
    sink_it(content);
}

void LogContentBufferSink::sink_it(const std::string_view message)
{
    if (enable_debug_info_) {
        ORIGIN_DEBUG_INFO("{}", message);
    }
    buffer_.emplace_back(message);
    if (buffer_.size() >= capacity_) {
        flush_it();
    }
}

void LogContentBufferSink::flush_it()
{
    if (enable_debug_info_) {
        ORIGIN_DEBUG_INFO(
            "LogContentBufferSink flush. disk: {}, buffer: {}.", disk_.size(), buffer_.size());
    }
    disk_.reserve(disk_.size() + buffer_.size());
    disk_.insert(disk_.end(), buffer_.begin(), buffer_.end());
    buffer_.clear();
}

}  // namespace logging_test
