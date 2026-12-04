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
    TimestampMs modifyTime{0};
    FileSize fileSize{0};
    LogFileInfo(uint32_t i, std::string_view f)
        : idx(i), file(f), modifyTime(get_file_modify_time(f)), fileSize(get_file_size(f))
    {
    }

    [[nodiscard]] std::string to_string() const
    {
        return std::format(
            "idx: {}, time: [{}], size: {}, file: \"{}\"",
            idx,
            origin::date_time::format_time_string(modifyTime, "%Y-%m-%d %H:%M:%S.%3f"),
            fileSize,
            file);
    }
};
}  // namespace

RotatingFileSinkImpl::RotatingFileSinkImpl() : RotatingFileSinkImpl(get_default_log_file("log")) {}

RotatingFileSinkImpl::RotatingFileSinkImpl(const std::string_view file, const bool rotateOnOpen)
    : RotatingFileSinkImpl(file,
                           RotatingFileSink::DEFAULT_MAX_FILE_SIZE,
                           RotatingFileSink::DEFAULT_MAX_FILES,
                           rotateOnOpen)
{
}

RotatingFileSinkImpl::RotatingFileSinkImpl(const std::string_view file,
                                           const uint32_t maxFileSize,
                                           const uint32_t maxFiles,
                                           const bool rotateOnOpen)
    : RotatingFileSinkImplBase(
          file,
          false,
          maxFiles,
          "rotating log file",
          std::format("RotatingFileSinkImpl, File: \"{}\", MaxFileSize: {}, MaxFiles: {}.",
                      file,
                      maxFileSize,
                      maxFiles)),
      _maxFileSize(maxFileSize)
{
    if (maxFileSize == 0) {
        ORIGIN_DEBUG_ERR("Create RotatingFileSinkImpl failed. maxFileSize is 0.");
        throw std::invalid_argument("maxFileSize is 0.");
    }

    if (maxFiles > RotatingFileSink::MAX_FILES) {
        ORIGIN_DEBUG_ERR("Create RotatingFileSinkImpl failed. maxFiles out of range.");
        throw std::out_of_range("maxFiles out of range.");
    }

    init_file_queue();

    if (rotateOnOpen) {
        rotate(get_next_file());  // rotate 内部会 enforce
    } else {
        enforce_max_files();  // 启动时收敛已有历史文件
    }
}

void RotatingFileSinkImpl::set_max_file_size(const uint32_t maxFileSize)
{
    std::lock_guard const lock(_sinkMtx);
    if (maxFileSize > 0) {
        _maxFileSize.store(maxFileSize);
    } else {
        ORIGIN_DEBUG_ERR("maxFileSize invalid: {}.", maxFileSize);
    }
}

uint32_t RotatingFileSinkImpl::max_file_size() const
{
    return _maxFileSize.load();
}

void RotatingFileSinkImpl::set_max_files(const uint32_t maxFiles)
{
    if (maxFiles <= RotatingFileSink::MAX_FILES) {
        set_max_files_it(maxFiles);
    } else {
        ORIGIN_DEBUG_ERR("maxFiles invalid: {}. maxFiles should be less than or equal to {}.",
                         maxFiles,
                         RotatingFileSink::MAX_FILES);
    }
}

uint32_t RotatingFileSinkImpl::max_files() const
{
    return max_files_it();
}

void RotatingFileSinkImpl::log_it(const LogMsg& logMsg)
{
    std::string content;
    _formatter->format(logMsg, content);

    if (content.size() + _fileWriter.size() > _maxFileSize.load()) {
        rotate(get_next_file());
    }
    sink_it(content);
}

void RotatingFileSinkImpl::init_file_queue()
{
    std::vector<LogFileInfo> logList;
    for (const auto& entry : std::filesystem::directory_iterator(_directory)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        uint32_t const idx = parse_log_index(entry.path().filename().string());

        if (idx < RotatingFileSink::MIN_INDEX || idx > RotatingFileSink::MAX_INDEX) {
            continue;
        }

        logList.emplace_back(idx, entry.path().string());
    }

    std::sort(
        logList.begin(), logList.end(), [](const LogFileInfo& a, const LogFileInfo& b) -> bool {
            if (a.modifyTime == b.modifyTime) {
                return a.idx < b.idx;
            } else {
                return a.modifyTime < b.modifyTime;
            };
        });

    set_next_idx(logList.empty() ? RotatingFileSink::MIN_INDEX : logList.back().idx + 1);
    for (const auto& logInfo : logList) {
        ORIGIN_DEBUG_DBG("Find rotating log file. {}", logInfo.to_string());
        push_back_file(logInfo.file);
    }
}

std::string RotatingFileSinkImpl::get_next_file()
{
    auto filename = std::format("{}{}{}{}", _filenameStem, SPLIT_CHAR, get_next_idx(), _extension);
    return join_paths({_directory, filename});
}

void RotatingFileSinkImpl::set_next_idx(const uint32_t idx)
{
    _nextIdx = idx;
    if (_nextIdx > RotatingFileSink::MAX_INDEX) {
        _nextIdx = RotatingFileSink::MIN_INDEX;
        ORIGIN_DEBUG_DBG("Rotate log file wrap around. nextIdx: {}.", _nextIdx);
    }
}

uint32_t RotatingFileSinkImpl::get_next_idx()
{
    uint32_t const idx = _nextIdx++;

    if (_nextIdx > RotatingFileSink::MAX_INDEX) {
        _nextIdx = RotatingFileSink::MIN_INDEX;
        ORIGIN_DEBUG_DBG("Rotate log file wrap around. nextIdx: {}.", _nextIdx);
    }
    return idx;
}

uint32_t RotatingFileSinkImpl::parse_log_index(const std::string_view filename) const
{
    constexpr uint32_t MIN_SUFFIX_LEN = 2;  // .1
    constexpr uint32_t MAX_SUFFIX_LEN = 6;  // .20000

    if (filename.size() < _filename.size() + MIN_SUFFIX_LEN ||
        filename.size() > _filename.size() + MAX_SUFFIX_LEN) {
        return 0;
    }

    if (get_extension(filename) != _extension) {
        return 0;
    }

    uint32_t i = 0;
    for (; i < _filenameStem.size(); ++i) {
        if (filename.at(i) != _filenameStem.at(i)) {
            return 0;
        }
    }

    if (filename.at(i++) != SPLIT_CHAR) {
        return 0;
    }

    if (filename.at(i) == '0') {
        return 0;
    }

    uint32_t logIdx = 0;
    for (; i < filename.size() - _extension.size(); ++i) {
        auto c = filename.at(i);
        if (c >= '0' && c <= '9') {
            logIdx = logIdx * 10 + static_cast<uint32_t>(c - '0');
        } else {
            return 0;
        }
    }

    return logIdx;
}

}  // namespace origin::logging::detail
