/**
 * @file daily_file_sink_impl.cpp
 * @brief daily_file_sink_impl 实现。
 */
#include "sinks/detail/daily_file_sink_impl.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "origin/common/constants/date_time_constants.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/date_time_types.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/file_writer.h"
#include "origin/filesystem/filesystem.h"

#include "origin/logging/log_msg.hpp"
#include "origin/logging/sinks/daily_file_sink.hpp"

#include "detail/log_file_utils.hpp"
#include "sinks/detail/rotating_file_sink_impl_base.hpp"

namespace origin::logging::detail {
using namespace origin::filesystem;
using namespace origin::date_time;

DailyFileSinkImpl::DailyFileSinkImpl()
    : DailyFileSinkImpl(get_default_log_file(),
                        DailyFileSink::DEFAULT_ROTATION_HOUR,
                        DailyFileSink::DEFAULT_ROTATION_MINUTE,
                        DailyFileSink::DEFAULT_MAX_FILES,
                        false)
{
}

DailyFileSinkImpl::DailyFileSinkImpl(const std::string_view file, const bool overwrite)
    : DailyFileSinkImpl(file,
                        DailyFileSink::DEFAULT_ROTATION_HOUR,
                        DailyFileSink::DEFAULT_ROTATION_MINUTE,
                        DailyFileSink::DEFAULT_MAX_FILES,
                        overwrite)
{
}

DailyFileSinkImpl::DailyFileSinkImpl(const std::string_view file,
                                     const uint32_t hour,
                                     const uint32_t minute,
                                     const bool overwrite)
    : DailyFileSinkImpl(file, hour, minute, DailyFileSink::DEFAULT_MAX_FILES, overwrite)
{
}

DailyFileSinkImpl::DailyFileSinkImpl(const std::string_view file,
                                     const uint32_t hour,
                                     const uint32_t minute,
                                     const uint32_t max_files,
                                     const bool overwrite)
    : RotatingFileSinkImplBase(
          file,
          overwrite,
          max_files,
          "daliy log file",
          std::format("DailyFileSinkImpl. file: \"{}\", hour: {}, minute: {}, max_files: {}.",
                      file,
                      hour,
                      minute,
                      max_files)),
      hour_(hour),
      minute_(minute)
{
    if (file.empty()) {
        ORIGIN_DEBUG_ERR("Create DailyFileSinkImpl failed. base_file empty.");
        throw std::invalid_argument("base_file empty.");
    }

    if (hour_ < MIN_HOUR || hour_ > MAX_HOUR) {
        ORIGIN_DEBUG_ERR("Create DailyFileSinkImpl failed. hour invalid: {}.", hour_);
        throw std::out_of_range("hour out of range.");
    }

    if (minute_ < MIN_MINUTE || minute_ > MAX_MINUTE) {
        ORIGIN_DEBUG_ERR("Create DailyFileSinkImpl failed. minute invalid: {}.", hour);
        throw std::out_of_range("minute out of range.");
    }

    if (max_files > DailyFileSink::MAX_FILES) {
        ORIGIN_DEBUG_ERR("Create DailyFileSinkImpl failed. max_files out of range: {}.", max_files);
        throw std::out_of_range("max_files out of range.");
    }

    TimestampMs const now = get_now_timestamp_ms();
    DateTimeSt date_time = timestamp_to_date_time(now);
    date_time.hour = hour_;
    date_time.minute = minute_;
    date_time.second = 0;
    date_time.millis = 0;
    rotate_time_ = date_time_to_timestamp(date_time);

    if (rotate_time_ < now) {
        rotate_time_ += MILLIS_PER_DAY;
    }
    file_time_ = rotate_time_ - MILLIS_PER_DAY;

    init_file_queue();
    enforce_max_files();
}

void DailyFileSinkImpl::set_max_files(const uint32_t max_files)
{
    if (max_files <= DailyFileSink::MAX_FILES) {
        set_max_files_it(max_files);
    } else {
        ORIGIN_DEBUG_ERR("max_files invalid: {}. max_files should be less than or equal to {}.",
                         max_files,
                         DailyFileSink::MAX_FILES);
    }
}
uint32_t DailyFileSinkImpl::max_files() const
{
    return max_files_it();
}

void DailyFileSinkImpl::log_it(const LogMsg& log_msg)
{
    if (log_msg.timestamp > rotate_time_) {
        if (file_writer_.size() > 0) {
            std::string const new_file = calc_log_file(file_time_);
            rotate(new_file);
        }
        while (rotate_time_ < log_msg.timestamp) {
            rotate_time_ += MILLIS_PER_DAY;
        }
        file_time_ = rotate_time_ - MILLIS_PER_DAY;
    }

    std::string content;
    formatter_->format(log_msg, content);
    sink_it(content);
}

TimestampMs DailyFileSinkImpl::parse_log_timestamp(const std::string_view filename)
{
    constexpr uint32_t kTimeStrLen = 9;
    if (filename.size() != filename_.size() + kTimeStrLen) {
        return 0;
    }

    if (get_extension(filename) != extension_) {
        return 0;
    }

    uint32_t idx = 0;
    for (; idx < filename_stem_.size(); ++idx) {
        if (filename.at(idx) != filename_stem_.at(idx)) {
            return 0;
        }
    }

    if (filename.at(idx++) != kSplitChar) {
        return 0;
    }

    DateTimeSt date_time;
    auto parse_number = [&](uint32_t len, uint32_t& number) -> bool {
        for (uint32_t i = 0; i < len; ++i) {
            char const c = filename[idx++];
            if (c < '0' || c > '9') {
                return false;
            }
            number = number * 10 + static_cast<uint32_t>(c - '0');
        }
        return true;
    };

    TimestampMs timestamp = 0;
    if (parse_number(4, date_time.year) && parse_number(2, date_time.month) &&
        parse_number(2, date_time.day)) {
        timestamp = date_time_to_timestamp(date_time);
    }

    return timestamp;
}

std::string DailyFileSinkImpl::calc_log_file(TimestampMs time)
{
    auto date_time = timestamp_to_date_time(time);
    auto filename = std::format("{}{}{:04}{:02}{:02}{}",
                                filename_stem_,
                                kSplitChar,
                                date_time.year,
                                date_time.month,
                                date_time.day,
                                extension_);
    return join_paths({directory_, filename});
}

void DailyFileSinkImpl::init_file_queue()
{
    std::vector<std::pair<TimestampMs, std::string>> log_list;
    for (const auto& entry : std::filesystem::directory_iterator(directory_)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        TimestampMs const timestamp = parse_log_timestamp(entry.path().filename().string());
        if (timestamp > file_time_) {
            continue;
        }

        std::string const file = entry.path().string();
        if (calc_log_file(timestamp) == file) {
            log_list.emplace_back(timestamp, file);
        }
    }

    std::sort(log_list.begin(), log_list.end());
    for (const auto& file_info : log_list) {
        push_back_file(file_info.second);
        ORIGIN_DEBUG_DBG("Find daily log file. file: \"{}\"", file_info.second);
    }
}

}  // namespace origin::logging::detail
