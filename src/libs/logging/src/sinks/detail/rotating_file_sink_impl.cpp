/**
 * @file rotating_file_sink_impl.cpp
 * @brief rotating_file_sink_impl 实现。
 */
#include "sinks/detail/rotating_file_sink_impl.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <format>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/file_writer.h"
#include "origin/filesystem/filesystem.h"

#include "origin/logging/log_msg.hpp"
#include "origin/logging/sinks/rotating_file_sink.hpp"

#include "detail/log_file_utils.hpp"
#include "sinks/detail/rotating_file_sink_impl_base.hpp"

namespace origin::logging::detail {
using namespace origin::filesystem;

namespace {
struct LogFileInfo {
    uint32_t idx{0};
    std::string file;
    TimestampMs modify_time{0};
    FileSize file_size{0};
    LogFileInfo(uint32_t i, std::string_view f)
        : idx(i), file(f), modify_time(get_file_modify_time(f)), file_size(get_file_size(f))
    {
    }

    [[nodiscard]] std::string to_string() const
    {
        return std::format(
            "idx: {}, time: [{}], size: {}, file: \"{}\"",
            idx,
            origin::date_time::format_time_string(modify_time, "%Y-%m-%d %H:%M:%S.%3f"),
            file_size,
            file);
    }
};
}  // namespace

RotatingFileSinkImpl::RotatingFileSinkImpl() : RotatingFileSinkImpl(get_default_log_file("log")) {}

RotatingFileSinkImpl::RotatingFileSinkImpl(const std::string_view file, const bool rotate_on_open)
    : RotatingFileSinkImpl(file,
                           RotatingFileSink::DEFAULT_MAX_FILE_SIZE,
                           RotatingFileSink::DEFAULT_MAX_FILES,
                           rotate_on_open)
{
}

RotatingFileSinkImpl::RotatingFileSinkImpl(const std::string_view file,
                                           const uint32_t max_file_size,
                                           const uint32_t max_files,
                                           const bool rotate_on_open)
    : RotatingFileSinkImplBase(
          file,
          false,
          max_files,
          "rotating log file",
          std::format("RotatingFileSinkImpl, File: \"{}\", MaxFileSize: {}, MaxFiles: {}.",
                      file,
                      max_file_size,
                      max_files)),
      max_file_size_(max_file_size)
{
    if (max_file_size == 0) {
        ORIGIN_DEBUG_ERR("Create RotatingFileSinkImpl failed. max_file_size is 0.");
        throw std::invalid_argument("max_file_size is 0.");
    }

    if (max_files > RotatingFileSink::MAX_FILES) {
        ORIGIN_DEBUG_ERR("Create RotatingFileSinkImpl failed. max_files out of range.");
        throw std::out_of_range("max_files out of range.");
    }

    init_file_queue();

    if (rotate_on_open) {
        rotate(get_next_file());  // rotate 内部会 enforce
    } else {
        enforce_max_files();  // 启动时收敛已有历史文件
    }
}

void RotatingFileSinkImpl::set_max_file_size(const uint32_t max_file_size)
{
    std::lock_guard const lock(sink_mtx_);
    if (max_file_size > 0) {
        max_file_size_.store(max_file_size);
    } else {
        ORIGIN_DEBUG_ERR("max_file_size invalid: {}.", max_file_size);
    }
}

uint32_t RotatingFileSinkImpl::max_file_size() const
{
    return max_file_size_.load();
}

void RotatingFileSinkImpl::set_max_files(const uint32_t max_files)
{
    if (max_files <= RotatingFileSink::MAX_FILES) {
        set_max_files_it(max_files);
    } else {
        ORIGIN_DEBUG_ERR("max_files invalid: {}. max_files should be less than or equal to {}.",
                         max_files,
                         RotatingFileSink::MAX_FILES);
    }
}

uint32_t RotatingFileSinkImpl::max_files() const
{
    return max_files_it();
}

void RotatingFileSinkImpl::log_it(const LogMsg& log_msg)
{
    std::string content;
    formatter_->format(log_msg, content);

    if (content.size() + file_writer_.size() > max_file_size_.load()) {
        rotate(get_next_file());
    }
    sink_it(content);
}

void RotatingFileSinkImpl::init_file_queue()
{
    std::vector<LogFileInfo> log_list;
    for (const auto& entry : std::filesystem::directory_iterator(directory_)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        uint32_t const idx = parse_log_index(entry.path().filename().string());

        if (idx < RotatingFileSink::MIN_INDEX || idx > RotatingFileSink::MAX_INDEX) {
            continue;
        }

        log_list.emplace_back(idx, entry.path().string());
    }

    std::sort(
        log_list.begin(), log_list.end(), [](const LogFileInfo& a, const LogFileInfo& b) -> bool {
            if (a.modify_time == b.modify_time) {
                return a.idx < b.idx;
            } else {
                return a.modify_time < b.modify_time;
            };
        });

    set_next_idx(log_list.empty() ? RotatingFileSink::MIN_INDEX : log_list.back().idx + 1);
    for (const auto& log_info : log_list) {
        ORIGIN_DEBUG_DBG("Find rotating log file. {}", log_info.to_string());
        push_back_file(log_info.file);
    }
}

std::string RotatingFileSinkImpl::get_next_file()
{
    auto filename = std::format("{}{}{}{}", filename_stem_, kSplitChar, get_next_idx(), extension_);
    return join_paths({directory_, filename});
}

void RotatingFileSinkImpl::set_next_idx(const uint32_t idx)
{
    next_idx_ = idx;
    if (next_idx_ > RotatingFileSink::MAX_INDEX) {
        next_idx_ = RotatingFileSink::MIN_INDEX;
        ORIGIN_DEBUG_DBG("Rotate log file wrap around. next_idx: {}.", next_idx_);
    }
}

uint32_t RotatingFileSinkImpl::get_next_idx()
{
    uint32_t const idx = next_idx_++;

    if (next_idx_ > RotatingFileSink::MAX_INDEX) {
        next_idx_ = RotatingFileSink::MIN_INDEX;
        ORIGIN_DEBUG_DBG("Rotate log file wrap around. next_idx: {}.", next_idx_);
    }
    return idx;
}

uint32_t RotatingFileSinkImpl::parse_log_index(const std::string_view filename) const
{
    constexpr uint32_t kMinSuffixLen = 2;  // .1
    constexpr uint32_t kMaxSuffixLen = 6;  // .20000

    if (filename.size() < filename_.size() + kMinSuffixLen ||
        filename.size() > filename_.size() + kMaxSuffixLen) {
        return 0;
    }

    if (get_extension(filename) != extension_) {
        return 0;
    }

    uint32_t i = 0;
    for (; i < filename_stem_.size(); ++i) {
        if (filename.at(i) != filename_stem_.at(i)) {
            return 0;
        }
    }

    if (filename.at(i++) != kSplitChar) {
        return 0;
    }

    if (filename.at(i) == '0') {
        return 0;
    }

    uint32_t log_idx = 0;
    for (; i < filename.size() - extension_.size(); ++i) {
        auto c = filename.at(i);
        if (c >= '0' && c <= '9') {
            log_idx = log_idx * 10 + static_cast<uint32_t>(c - '0');
        } else {
            return 0;
        }
    }

    return log_idx;
}

}  // namespace origin::logging::detail
