/**
 * @file tid_msg_map_sink.cpp
 * @brief tid_msg_map_sink 测试。
 */
#include "detail/mock_sinks/tid_msg_map_sink.hpp"

#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/types/thread_types.h"

#include "origin/logging/log_msg.hpp"

using namespace origin::logging;

namespace logging_test {
void TidMsgMapSink::log_it(const LogMsg& log_msg)
{
    if (enable_debug_info_) {
        std::string content;
        formatter_->format(log_msg, content);
        std::cout << content << std::endl;
    }
    buffer_[log_msg.thread_id].push_back(log_msg);
}

const std::map<ThreadId, std::vector<LogMsg>>& TidMsgMapSink::buffer()
{
    std::lock_guard<std::mutex> const lock(sink_mtx_);
    return buffer_;
}

void TidMsgMapSink::clear_it()
{
    if (enable_debug_info_) {
        ORIGIN_DEBUG_INFO("TidMsgMapSink clear. buffer: {}.", buffer_.size());
    }
    buffer_.clear();
}
}  // namespace logging_test
