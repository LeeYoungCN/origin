/**
 * @file rotating_file_sink_impl_base.cpp
 * @brief rotating_file_sink_impl_base 实现。
 */
#include "sinks/detail/rotating_file_sink_impl_base.hpp"

#include <atomic>
#include <cstdint>
#include <deque>
#include <format>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"

#include "sinks/detail/basic_file_sink_impl.hpp"

namespace origin::logging::detail {
using namespace origin::filesystem;
using namespace origin::date_time;
constexpr uint32_t kDeleteFileRetry = 3;
constexpr uint32_t kDeleteFileSleepMs = 10;
constexpr uint32_t kRenameFileRetry = 3;
constexpr uint32_t kRenameFileSleepMs = 10;

namespace {
bool delete_file_retry(const std::string_view file,
                       const uint32_t max_retry,
                       const uint32_t interval_ms)
{
    for (uint32_t i = 0; i < max_retry; i++) {
        if (delete_file(file) == ERR_COMM_SUCCESS) {
            ORIGIN_DEBUG_TRACE("Delete file success. file: \"{}\".", file);
            return true;
        }
        sleep_ms(interval_ms);
    }

    ORIGIN_DEBUG_ERROR("Delete file failed. file: \"{}\".", file);
    return false;
}

bool rename_file_retry(const std::string_view src,
                       const std::string_view dest,
                       const bool overwrite,
                       const uint32_t max_retry,
                       const uint32_t interval_ms)
{
    for (uint32_t i = 0; i < max_retry; i++) {
        if (rename_file(src, dest, overwrite) == ERR_COMM_SUCCESS) {
            ORIGIN_DEBUG_TRACE("Rename file success. file: \"{}\".", dest);
            return true;
        }
        sleep_ms(interval_ms);
    }

    ORIGIN_DEBUG_ERROR("Rename file failed. file: \"{}\".", dest);
    return false;
}
}  // namespace

RotatingFileSinkImplBase::RotatingFileSinkImplBase(const std::string_view file,
                                                   const bool overwrite,
                                                   const uint32_t max_files,
                                                   const std::string_view item_name,
                                                   const std::string_view param_str)
    : BasicFileSinkImpl(file, overwrite, param_str), max_files_(max_files), item_name_(item_name)
{
}

std::vector<std::string> RotatingFileSinkImplBase::get_file_list() const
{
    std::lock_guard const lock(sink_mtx_);
    std::vector<std::string> rst;
    rst.reserve(file_queue_.size());
    for (auto& i : file_queue_) {
        rst.push_back(i);
    }
    return rst;
}

void RotatingFileSinkImplBase::set_max_files_it(const uint32_t max_files)
{
    max_files_.store(max_files);
}

uint32_t RotatingFileSinkImplBase::max_files_it() const
{
    return max_files_.load();
}

void RotatingFileSinkImplBase::push_back_file(const std::string_view file)
{
    file_queue_.emplace_back(file);
    ORIGIN_DEBUG_TRACE("Enqueue {}. {}", item_name_, file);
}

void RotatingFileSinkImplBase::rotate(const std::string_view new_file)
{
    if (const auto errc = file_writer_.close(); errc != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("Close log file before rotation failed. file: \"{}\", msg: {}.",
                           file(),
                           get_error_message(errc));
        // 不阻断轮转：旧数据可能丢失，但句柄通常已关闭，仍应尝试恢复写入。
    }

    if (rename_file_retry(file(), new_file, true, kRenameFileRetry, kRenameFileSleepMs)) {
        // rename 成功即视为轮转成功；先入队，避免 reopen 失败时历史文件丢失。
        push_back_file(new_file);
        ORIGIN_DEBUG_DBG("Rotate log file success. {}", new_file);

        if (const auto errc = file_writer_.reopen(true); errc != ERR_COMM_SUCCESS) {
            ORIGIN_DEBUG_ERROR("Failed to reopen log file after rotation. file: \"{}\", msg: {}.",
                               new_file,
                               get_error_message(errc));
        }
    } else if (const auto errc = file_writer_.reopen(false); errc != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("Failed to reopen log file after rename failure. file: \"{}\", msg: {}.",
                           file(),
                           get_error_message(errc));
    }

    // 清理不依赖重开结果；轮转/重开失败时也要按 max_files 收敛历史文件。
    enforce_max_files();
}

void RotatingFileSinkImplBase::enforce_max_files()
{
    // 保证剩余文件不超过最大文件数量，直到把能删除的都删了。
    while (file_queue_.size() > max_files_.load()) {
        auto file = file_queue_.front();
        if (!delete_file_retry(file, kDeleteFileRetry, kDeleteFileSleepMs)) {
            ORIGIN_DEBUG_ERROR("Delete {} failed. {}", item_name_, file);
        } else {
            ORIGIN_DEBUG_DBG("Delete {} success. {}", item_name_, file);
        }
        file_queue_.pop_front();
    }
}

}  // namespace origin::logging::detail
