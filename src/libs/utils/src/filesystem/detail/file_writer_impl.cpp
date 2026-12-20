/**
 * @file file_writer_impl.cpp
 * @brief file_writer_impl 实现。
 */
#include "filesystem/detail/file_writer_impl.hpp"

#include <cerrno>
#include <fstream>
#include <ios>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "filesystem/detail/entry_type.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace {
constexpr const char* mode_to_string(bool overwrite) noexcept
{
    return overwrite ? "overwrite" : "append";
}

[[noreturn]] void throw_file_writer_error(const ErrorCode errc, std::string_view file)
{
    ORIGIN_DEBUG_ERR("Open file failed. file: \"{}\", msg: {}.", file, get_utils_err_msg(errc));

    std::string message = "Failed to open file: \"";
    message.append(file).append("\", msg: ").append(get_utils_err_msg(errc));

    if (errc == ERR_COMM_PARAM_EMPTY || errc == ERR_COMM_PARAM_INVALID ||
        errc == ERR_UTILS_PATH_INVALID || errc == ERR_UTILS_PATH_UTF8_INVALID) {
        throw std::invalid_argument(message);
    }
    throw std::runtime_error(message);
}
}  // namespace

namespace origin::filesystem::detail {

FileWriterImpl::FileWriterImpl(std::string_view file, bool overwrite)
{
    if (file.empty()) {
        throw_file_writer_error(ERR_COMM_PARAM_EMPTY, file);
    }

    if (const ErrorCode errc = make_absolute_path(file, file_); errc != ERR_COMM_SUCCESS) {
        throw_file_writer_error(errc, file);
    }

    // make_absolute_path 已完成 UTF-8 校验与绝对化，这里只转换为打开流所需的原生路径。
    if (!utf8_to_path(file_, fs_file_)) {
        throw_file_writer_error(ERR_UTILS_PATH_UTF8_INVALID, file_);
    }

    EntryType type = EntryType::UNKNOWN;
    if (const ErrorCode errc = get_entry_type(fs_file_, type); errc != ERR_COMM_SUCCESS) {
        throw_file_writer_error(errc, file_);
    }
    if (type != EntryType::FILE && type != EntryType::NONEXISTENT) {
        throw_file_writer_error(ERR_UTILS_NOT_FILE, file_);
    }

    if (const ErrorCode errc = create_directory(get_parent_path(file_));
        errc != ERR_COMM_SUCCESS) {
        throw_file_writer_error(errc, file_);
    }

    if (const ErrorCode errc = open_it(overwrite); errc != ERR_COMM_SUCCESS) {
        throw_file_writer_error(errc, file_);
    }
}

ErrorCode FileWriterImpl::close_it()
{
    if (!stream_.is_open()) {
        return ERR_COMM_SUCCESS;
    }

    stream_.close();
    if (!stream_.is_open()) {
        curr_size_ = 0;
    }
    if (stream_.fail()) {
        const ErrorCode errc = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR(
            "Close file failed. file: \"{}\", msg: {}.", file_.c_str(), get_utils_err_msg(errc));
        return errc;
    }

    ORIGIN_DEBUG_TRACE("Close file success. file: \"{}\".", file_.data());
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::open_it(bool overwrite)
{
    const std::ios::openmode mode = std::ios::binary | std::ios::out |
                                    (overwrite ? std::ios::trunc : std::ios::app);
    stream_ = std::ofstream(fs_file_, mode);

    date_time::sleep_ms(origin::filesystem::FILE_OPEN_INTERVAL_MS);

    if (!stream_.is_open()) {
        std::error_code const ec(errno, std::generic_category());
        const ErrorCode errc = to_error_code(ec);
        ORIGIN_DEBUG_ERR("Open file failed. file: \"{}\", mode: {}, msg: {}",
                         file_,
                         mode_to_string(overwrite),
                         get_utils_err_msg(errc));
        return errc;
    }

    FileSize size = 0;
    if (const ErrorCode errc = get_file_size(file_, size); errc != ERR_COMM_SUCCESS) {
        return errc;
    }
    curr_size_ = size;

    ORIGIN_DEBUG_TRACE(
        "Open file success. file: \"{}\", mode: {}.", file_.data(), mode_to_string(overwrite));
    return ERR_COMM_SUCCESS;
}

FileSize FileWriterImpl::get_file_size_it() const
{
    return get_file_size(file_);
}

ErrorCode FileWriterImpl::reopen(bool overwrite)
{
    std::lock_guard lock(mtx_);
    (void)close_it();

    // close 失败时旧流状态不可信，丢弃后强制重新关联；close 错误只记录，不阻断恢复。
    stream_ = std::ofstream{};
    return open_it(overwrite);
}

ErrorCode FileWriterImpl::close()
{
    std::lock_guard lock(mtx_);
    return close_it();
}

ErrorCode FileWriterImpl::write_it(std::string_view str)
{
    if (!stream_.is_open()) {
        const ErrorCode errc = ERR_UTILS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERR(
            "Write failed. file: \"{}\", msg: {}.", file_.c_str(), get_utils_err_msg(errc));
        return errc;
    }

    stream_.write(str.data(), static_cast<std::streamsize>(str.size()));
    if (stream_.fail()) {
        const ErrorCode errc = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR(
            "Write failed. file: \"{}\", msg: {}.", file_.c_str(), get_utils_err_msg(errc));
        return errc;
    }

    curr_size_ += str.size();
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::write(std::string_view str)
{
    std::lock_guard lock(mtx_);
    return write_it(str);
}

ErrorCode FileWriterImpl::write_line(std::string_view str)
{
    std::lock_guard lock(mtx_);
    if (const ErrorCode errc = write_it(str); errc != ERR_COMM_SUCCESS) {
        return errc;
    }

    stream_.put('\n');
    if (stream_.fail()) {
        const ErrorCode errc = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR("Write line failed. file: \"{}\", msg: {}.",
                         file_.c_str(),
                         get_utils_err_msg(errc));
        return errc;
    }

    curr_size_++;
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::flush()
{
    std::lock_guard lock(mtx_);
    if (!stream_.is_open()) {
        const ErrorCode errc = ERR_UTILS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERR(
            "Flush failed. file: \"{}\", msg: {}.", file_.c_str(), get_utils_err_msg(errc));
        return errc;
    }

    stream_.flush();
    if (stream_.fail()) {
        const ErrorCode errc = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR(
            "Flush failed. file: \"{}\", msg: {}.", file_.c_str(), get_utils_err_msg(errc));
        return errc;
    }

    curr_size_ = get_file_size_it();
    return ERR_COMM_SUCCESS;
}

FileSize FileWriterImpl::size() const
{
    std::lock_guard lock(mtx_);
    if (stream_.is_open()) {
        return curr_size_;
    }
    FileSize size = 0;
    (void)get_file_size(file_, size);
    return size;
}

std::string FileWriterImpl::filename_stem() const
{
    return get_stem(file_);
}

std::string FileWriterImpl::filename() const
{
    return get_filename(file_);
}

std::string FileWriterImpl::directory() const
{
    return get_parent_path(file_);
}

std::string FileWriterImpl::full_path() const
{
    return file_;
}

std::string FileWriterImpl::extension() const
{
    return get_extension(file_);
}

}  // namespace origin::filesystem::detail
