/**
 * @file log_msg.cpp
 * @brief log_msg 实现。
 */
#include "origin/logging/log_msg.hpp"

#include <string>
#include <string_view>

#include "origin/date_time/date_time.h"
#include "origin/process/process.h"
#include "origin/thread/thread.h"

#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"

namespace origin::logging {
LogMsg create_log_msg(const LogSource& source,
                      const std::string_view logger_name,
                      const LogLevel level,
                      const std::string_view message)
{
    LogMsg msg{};
    init_log_msg(source, logger_name, level, message, msg);
    return msg;
}

void init_log_msg(const LogSource& source,
                  const std::string_view logger_name,
                  const LogLevel level,
                  const std::string_view message,
                  LogMsg& msg)
{
    msg.logger_name = logger_name;
    msg.level = level;
    msg.data = message;
    msg.source = source;
    msg.timestamp = date_time::get_now_timestamp_ms();
    msg.thread_id = thread::get_curr_thread_id();
    msg.proc_id = process::get_curr_proc_id();
}
}  // namespace origin::logging
