/**
 * @file stream_sink_impl.cpp
 * @brief stream_sink_impl 实现。
 */
#include "sinks/detail/stream_sink_impl.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

#include "origin/logging/log_msg.hpp"

#include "sinks/detail/sink_impl_base.hpp"

namespace origin::logging::detail {
StreamSinkImpl::StreamSinkImpl() : SinkImplBase("StreamSink.") {}

StreamSinkImpl::StreamSinkImpl(std::ostream& stream, const std::string_view param_string)
    : SinkImplBase(param_string), stream_(stream)
{
}

void StreamSinkImpl::log_it(const LogMsg& log_msg)
{
    std::string content;
    formatter_->format(log_msg, content);
    sink_it(content);
}

void StreamSinkImpl::sink_it(const std::string_view message) const
{
    stream_ << message << '\n';
    if (stream_.fail()) {
        throw std::runtime_error("Failed to write stream log.");
    }
}

void StreamSinkImpl::flush_it()
{
    stream_.flush();
    if (stream_.fail()) {
        throw std::runtime_error("Failed to flush stream log.");
    }
}

}  // namespace origin::logging::detail
