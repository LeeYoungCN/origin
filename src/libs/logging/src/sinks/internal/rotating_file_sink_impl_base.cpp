#include "sinks/internal/rotating_file_sink_impl_base.hpp"

#include <atomic>
#include <cstdint>
#include <deque>
#include <format>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/debug/debug_logger.h"

#include "origin/utils/utils_error_code.h"

#include "internal/common.hpp"
#include "sinks/internal/basic_file_sink_impl.hpp"

namespace origin::logging {
using namespace origin::filesystem;
constexpr uint32_t DELETE_FILE_RETRY = 3;
constexpr uint32_t DELETE_FILE_SLEEP_MS = 10;
constexpr uint32_t RENAME_FILE_RETRY = 3;
constexpr uint32_t RENAME_FILE_SLEEP_MS = 10;

RotatingFileSinkImplBase::RotatingFileSinkImplBase(const std::string_view file,
                                                   const bool overwrite,
                                                   const uint32_t maxFiles,
                                                   const std::string_view itemName,
                                                   const std::string_view paramStr)
    : BasicFileSinkImpl(file, overwrite, paramStr), _maxFiles(maxFiles), _itemName(itemName)
{
}

std::vector<std::string> RotatingFileSinkImplBase::get_file_list() const
{
    std::lock_guard const lock(_sinkMtx);
    std::vector<std::string> rst;
    rst.reserve(_fileQue.size());
    for (auto& i : _fileQue) {
        rst.push_back(i);
    }
    return rst;
}

void RotatingFileSinkImplBase::set_max_files_it(const uint32_t maxFiles)
{
    _maxFiles.store(maxFiles);
}

uint32_t RotatingFileSinkImplBase::max_files_it() const
{
    return _maxFiles.load();
}

void RotatingFileSinkImplBase::push_back_file(const std::string_view file)
{
    _fileQue.emplace_back(file);
    ORIGIN_DEBUG_TRACE("Enqueue {}. {}", _itemName, file);
}

void RotatingFileSinkImplBase::rotate(const std::string_view newFile)
{
    (void)_fileWriter.close();

    if (rename_file_retry(file(), newFile, true, RENAME_FILE_RETRY, RENAME_FILE_SLEEP_MS)) {
        if (const auto errc = _fileWriter.reopen(true); errc != ERR_COMM_SUCCESS) {
            throw std::runtime_error(
                "Failed to reopen log file after rotation: " + std::string(newFile) +
                ", msg: " + std::string(get_utils_err_msg(errc)));
        }
        push_back_file(newFile);
        ORIGIN_DEBUG_DBG("Rotate log file success. {}", newFile);
    } else if (const auto errc = _fileWriter.reopen(false); errc != ERR_COMM_SUCCESS) {
        throw std::runtime_error(
            "Failed to reopen log file after rename failure: " + std::string(file()) +
            ", msg: " + std::string(get_utils_err_msg(errc)));
    }

    delete_overflow_file();
}

void RotatingFileSinkImplBase::delete_overflow_file()
{
    // 保证剩余文件不超过最大文件数量，直到把能删除的都删了。
    while (_fileQue.size() > _maxFiles.load()) {
        auto file = _fileQue.front();
        if (!delete_file_retry(file, DELETE_FILE_RETRY, DELETE_FILE_SLEEP_MS)) {
            ORIGIN_DEBUG_ERR("Delete {} failed. {}", _itemName, file);
        } else {
            ORIGIN_DEBUG_DBG("Delete {} success. {}", _itemName, file);
        }
        _fileQue.pop_front();
    }
}

}  // namespace origin::logging
