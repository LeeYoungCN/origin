/**
 * @file pattern_formatter_impl.cpp
 * @brief pattern_formatter_impl 实现。
 */
#include "formatters/detail/pattern_formatter_impl.hpp"

#include <cstdint>
#include <format>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/types/date_time_types.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"

using namespace origin::date_time;
using namespace origin::filesystem;

namespace origin::logging::detail {

PatternFormatterImpl::PatternFormatterImpl(const std::string_view pattern) : pattern_(pattern)
{
    if (pattern_.empty()) {
        ORIGIN_DEBUG_ERROR("PatternFormatter create failed. pattern is empty.");
        throw std::invalid_argument("pattern is empty.");
    }
}

void PatternFormatterImpl::format(const LogMsg& log_msg, std::string& content)
{
    constexpr uint32_t kLogContentDefaultLen = 256;
    content.reserve(kLogContentDefaultLen);
    bool need_trans = false;
    for (const char& c : pattern_) {
        if (need_trans) {
            log_msg_to_content(c, log_msg, content);
            need_trans = false;
        } else if (c == '%') {
            need_trans = true;
        } else {
            content.push_back(c);
        }
    }
}

void PatternFormatterImpl::format_time(const LogMsg& log_msg, std::string& log_content)
{
    DateTimeSt datetime = timestamp_to_date_time(log_msg.timestamp);
    std::format_to(std::back_insert_iterator(log_content),
                   "{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:03}",
                   datetime.year,
                   datetime.month,
                   datetime.day,
                   datetime.hour,
                   datetime.minute,
                   datetime.second,
                   datetime.millis);
}

void PatternFormatterImpl::log_msg_to_content(char symbol,
                                              const LogMsg& log_msg,
                                              std::string& log_content)
{
    switch (symbol) {
        case 'd':  // datetime
            format_time(log_msg, log_content);
            break;
        case 'n':  // logger name
            log_content.append(log_msg.logger_name);
            break;
        case 'l':  // lower level abbr name
            log_content.append(log_level_abbr_name(log_msg.level));
            break;
        case 'L':  // upper level full name
            log_content.append(log_level_full_name(log_msg.level));
            break;
        case 's':  // file name
            log_content.append(
                (log_msg.source.file.empty() ? "Filename" : get_filename(log_msg.source.file)));
            break;
        case 'g':  // file path
            log_content.append(log_msg.source.file.empty() ? "FilePath" : log_msg.source.file);
            break;
        case '#':  // lineNumber
            log_content.append(std::to_string(log_msg.source.line));
            break;
        case '!':  // function name
            log_content.append(log_msg.source.func.empty() ? "Function" : log_msg.source.func);
            break;
        case 't':  // thread id
            log_content.append(std::to_string(log_msg.thread_id));
            break;
        case 'P':  // process id
            log_content.append(std::to_string(log_msg.proc_id));
            break;
        case 'v':  // message
            log_content.append(log_msg.data);
            break;
        case '%':
            log_content.push_back('%');
            break;
        default:
            log_content.push_back('%');
            log_content.push_back(symbol);
            break;
    }
}

std::unique_ptr<Formatter> PatternFormatterImpl::clone() const
{
    return std::make_unique<PatternFormatterImpl>(pattern_);
}
}  // namespace origin::logging::detail
