/**
 * @file log_msg.hpp
 * @brief 日志消息结构。
 */
#ifndef ORIGIN_LOGGING_LOG_MSG_HPP
#define ORIGIN_LOGGING_LOG_MSG_HPP

#include <string>
#include <string_view>

#include "origin/common/types/date_time_types.h"
#include "origin/common/types/process_types.h"
#include "origin/common/types/thread_types.h"

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"

namespace origin::logging {
/**
 * @brief 一条日志消息的完整数据。
 *
 * 由调用点快照生成：时间戳、线程 ID、进程 ID 在构造时固定，之后不再变化；
 * 字符串成员全部是拷贝，投递到线程池或跨线程传递时不需要额外同步。
 */
struct LogMsg {
    std::string logger_name;          // 产生该消息的 logger 名称
    LogLevel level{LogLevel::Debug};  // 日志级别
    std::string data;                 // 已格式化好的日志正文
    LogSource source;                 // 调用点信息（文件/行号/函数）
    TimestampMs timestamp{0};         // 毫秒时间戳，由 init_log_msg 填入当前时间
    ThreadId thread_id{0};            // 写日志的线程 ID
    ProcessId proc_id{0};             // 当前进程 ID
};

/**
 * @brief 构造一条 LogMsg：拷贝名称、级别、正文、来源，并快照当前时间、线程 ID、进程 ID。
 *
 * @param source 调用点信息，通常传 `LOG_SRC_LOCAL`
 * @param logger_name 产生该消息的 logger 名称
 * @param level 日志级别
 * @param message 已格式化好的日志正文（UTF-8）
 * @return 填好的 LogMsg 值
 */
LOGGING_API LogMsg create_log_msg(const LogSource& source,
                                  std::string_view logger_name,
                                  LogLevel level,
                                  std::string_view message);

/**
 * @brief 与 `create_log_msg` 等价，但写入调用方提供的对象，避免多一次移动/构造。
 *
 * @param source 调用点信息，通常传 `LOG_SRC_LOCAL`
 * @param logger_name 产生该消息的 logger 名称
 * @param level 日志级别
 * @param message 已格式化好的日志正文（UTF-8）
 * @param msg 输出参数，原有内容会被覆盖
 */
LOGGING_API void init_log_msg(const LogSource& source,
                              std::string_view logger_name,
                              LogLevel level,
                              std::string_view message,
                              LogMsg& msg);
}  // namespace origin::logging
#endif  // ORIGIN_LOGGING_LOG_MSG_HPP
