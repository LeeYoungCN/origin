/**
 * @file stream_sink_impl.hpp
 * @brief stream_sink_impl 声明。
 */
#ifndef ORIGIN_LOGGING_SINKS_DETAIL_STREAM_SINK_IMPL_HPP
#define ORIGIN_LOGGING_SINKS_DETAIL_STREAM_SINK_IMPL_HPP

#include <iostream>
#include <ostream>
#include <string_view>

#include "origin/logging/log_msg.hpp"

#include "sinks/detail/sink_impl_base.hpp"

namespace origin::logging::detail {
class StreamSinkImpl : public SinkImplBase {
public:
    StreamSinkImpl();
    StreamSinkImpl(std::ostream& stream, std::string_view param_string);
    ~StreamSinkImpl() override = default;

protected:
    void log_it(const LogMsg& log_msg) override;
    void flush_it() override;
    void sink_it(std::string_view message) const;

private:
    std::ostream& stream_ = std::cout;
};
}  // namespace origin::logging::detail
#endif  // ORIGIN_LOGGING_SINKS_DETAIL_STREAM_SINK_IMPL_HPP
