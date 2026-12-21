/**
 * @file tid_msg_map_sink.hpp
 * @brief tid_msg_map_sink 测试。
 */
#ifndef LOGGING_TEST_TID_MSG_SINK_HPP
#define LOGGING_TEST_TID_MSG_SINK_HPP

#include <map>
#include <vector>

#include "origin/common/types/thread_types.h"

#include "origin/logging/log_msg.hpp"

#include "detail/mock_sinks/base_test_sink.hpp"

namespace logging_test {
class TidMsgMapSink : public BaseTestSink {
public:
    TidMsgMapSink() : BaseTestSink("TidMsgMapSink.") {};
    ~TidMsgMapSink() override = default;

    const std::map<ThreadId, std::vector<origin::logging::LogMsg>>& buffer();

protected:
    void clear_it() override;
    void log_it(const origin::logging::LogMsg& log_msg) override;
    void flush_it() override {}

private:
    std::map<ThreadId, std::vector<origin::logging::LogMsg>> buffer_;
};
}  // namespace logging_test
#endif  // LOGGING_TEST_TID_MSG_SINK_HPP
