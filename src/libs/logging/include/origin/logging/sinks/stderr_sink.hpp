/**
 * @file stderr_sink.hpp
 * @brief stderr sink。
 */
#ifndef ORIGIN_LOGGING_SINKS_STDERR_SINK_HPP
#define ORIGIN_LOGGING_SINKS_STDERR_SINK_HPP

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/sinks/sink_base.hpp"

namespace origin::logging {
/**
 * @brief 把日志写到标准错误（`std::cerr`）的 sink。
 *
 * 每条日志后追加换行；默认使用 `PatternFormatter`。写失败时在内部捕获并用
 * `ORIGIN_DEBUG_ERROR` 上报，不向调用方抛。
 */
class LOGGING_API StderrSink : public SinkBase {
public:
    StderrSink();
    ~StderrSink() override = default;
};
}  // namespace origin::logging
#endif  // ORIGIN_LOGGING_SINKS_STDERR_SINK_HPP
