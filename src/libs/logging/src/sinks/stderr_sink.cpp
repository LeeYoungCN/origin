/**
 * @file stderr_sink.cpp
 * @brief stderr_sink 实现。
 */
#include "origin/logging/sinks/stderr_sink.hpp"

#include <iostream>
#include <memory>

#include "origin/logging/sinks/sink_base.hpp"

#include "sinks/detail/stream_sink_impl.hpp"

namespace origin::logging {
using detail::StreamSinkImpl;
StderrSink::StderrSink() : SinkBase(std::make_unique<StreamSinkImpl>(std::cerr, "StderrSink.")) {}

}  // namespace origin::logging
