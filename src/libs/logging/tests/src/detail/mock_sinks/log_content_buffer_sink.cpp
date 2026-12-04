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

#include "origin/common/debug/debug_logger.h"

#include "origin/logging/log_msg.hpp"

#include "detail/mock_sinks/base_test_sink.hpp"

namespace logging_test {
LogContentBufferSink::LogContentBufferSink() : LogContentBufferSink(1024) {}

LogContentBufferSink::LogContentBufferSink(uint32_t capacity)
    : BaseTestSink(std::string("LogContentBufferSink, Capacity: ") + std::to_string(capacity)),
      _capacity(capacity)
{
    _buffer.reserve(_capacity);
}

uint32_t LogContentBufferSink::capacity() const
{
    return _capacity;
}

const std::vector<std::string>& LogContentBufferSink::buffer()
{
    std::lock_guard const lock(_sinkMtx);
    return _buffer;
}

const std::vector<std::string>& LogContentBufferSink::disk()
{
    std::lock_guard<std::mutex> const lock(_sinkMtx);
    return _disk;
}

void LogContentBufferSink::clear_it()
{
    if (_enableDebugInfo) {
        ORIGIN_DEBUG_INFO(
            "LogContentBufferSink clear. disk: {}, buffer: {}.", _disk.size(), _buffer.size());
    }
    _buffer.clear();
    _disk.clear();
}

void LogContentBufferSink::log_it(const LogMsg& logMsg)
{
    std::string content;
    _formatter->format(logMsg, content);
    sink_it(content);
}

void LogContentBufferSink::sink_it(const std::string_view message)
{
    if (_enableDebugInfo) {
        ORIGIN_DEBUG_INFO("{}", message);
    }
    _buffer.emplace_back(message);
    if (_buffer.size() >= _capacity) {
        flush_it();
    }
}

void LogContentBufferSink::flush_it()
{
    if (_enableDebugInfo) {
        ORIGIN_DEBUG_INFO(
            "LogContentBufferSink flush. disk: {}, buffer: {}.", _disk.size(), _buffer.size());
    }
    _disk.reserve(_disk.size() + _buffer.size());
    _disk.insert(_disk.end(), _buffer.begin(), _buffer.end());
    _buffer.clear();
}

}  // namespace logging_test
