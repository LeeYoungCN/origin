/**
 * @file stdout_sink.cpp
 * @brief stdout_sink 实现。
 */
#include "origin/logging/sinks/stdout_sink.hpp"

#include <iostream>
#include <memory>

#include "origin/logging/sinks/sink_base.hpp"

#include "sinks/detail/stream_sink_impl.hpp"

namespace origin::logging {
using detail::StreamSinkImpl;
StdoutSink::StdoutSink() : SinkBase(std::make_unique<StreamSinkImpl>(std::cout, "StdoutSink.")) {}

}  // namespace origin::logging
