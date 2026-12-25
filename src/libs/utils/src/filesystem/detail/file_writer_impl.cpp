/**
 * @file file_writer_impl.cpp
 * @brief file_writer_impl 实现。
 */
#include "filesystem/detail/file_writer_impl.hpp"

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/native/file_handle.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace {
constexpr const char* mode_to_string(bool overwrite) noexcept
{
    return overwrite ? "overwrite" : "append";
}

[[noreturn]] void throw_file_writer_error(const ErrorCode errc, std::string_view file)
{
    ORIGIN_DEBUG_ERROR("Open file failed. file: \"{}\", msg: {}.", file, get_error_message(errc));

    std::string message = "Failed to open file: \"";
    message.append(file).append("\", msg: ").append(get_error_message(errc));

    if (errc == ERR_COMM_PARAM_EMPTY || errc == ERR_COMM_PARAM_INVALID ||
        errc == ERR_FILESYS_PATH_INVALID || errc == ERR_FILESYS_PATH_UTF8_INVALID) {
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
        throw_file_writer_error(ERR_FILESYS_PATH_UTF8_INVALID, file_);
    }

    EntryType type = EntryType::Unknown;
    if (const ErrorCode errc = get_entry_type(fs_file_, type); errc != ERR_COMM_SUCCESS) {
        throw_file_writer_error(errc, file_);
    }
    if (type != EntryType::File && type != EntryType::Nonexistent) {
        throw_file_writer_error(ERR_FILESYS_NOT_FILE, file_);
    }

    if (const ErrorCode errc = create_directory(get_parent_path(file_)); errc != ERR_COMM_SUCCESS) {
        throw_file_writer_error(errc, file_);
    }

    if (const ErrorCode errc = open_it(overwrite); errc != ERR_COMM_SUCCESS) {
        throw_file_writer_error(errc, file_);
    }
}

ErrorCode FileWriterImpl::close_it()
{
    if (!stream_) {
        return ERR_COMM_SUCCESS;
    }

    reset_io_errno();
    const int close_rc = std::fclose(stream_.release());
    const int close_errno = errno;
    curr_size_ = 0;
    if (close_rc != 0) {
        const ErrorCode errc = to_error_code_from_io_error(close_errno);
        ORIGIN_DEBUG_ERROR(
            "Close file failed. file: \"{}\", msg: {}.", file_.c_str(), get_error_message(errc));
        return errc;
    }

    ORIGIN_DEBUG_TRACE("Close file success. file: \"{}\".", file_.data());
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::open_it(bool overwrite)
{
    const char* mode = overwrite ? "wb" : "ab";
    reset_io_errno();
    stream_ = open_file(fs_file_, mode);
    const int open_errno = errno;

    if (!stream_) {
        const ErrorCode errc = to_error_code_from_io_error(open_errno);
        ORIGIN_DEBUG_ERROR("Open file failed. file: \"{}\", mode: {}, msg: {}",
                           file_,
                           mode_to_string(overwrite),
                           get_error_message(errc));
        return errc;
    }

    // 追加模式打开时 CRT 初始位置在文件开头，统一定位到末尾，保证 tell() 即文件大小。
    if (const ErrorCode errc = stream_.seek(0, SeekOrigin::End); errc != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("Seek file failed. file: \"{}\", msg: {}.",
                           file_.c_str(),
                           get_error_message(errc));
        return errc;
    }

    std::uint64_t pos = 0;
    if (const ErrorCode errc = stream_.tell(pos); errc != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("Tell file failed. file: \"{}\", msg: {}.",
                           file_.c_str(),
                           get_error_message(errc));
        return errc;
    }
    curr_size_ = static_cast<FileSize>(pos);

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
    stream_.reset();
    return open_it(overwrite);
}

ErrorCode FileWriterImpl::close()
{
    std::lock_guard lock(mtx_);
    return close_it();
}

ErrorCode FileWriterImpl::write_it(std::string_view str)
{
    if (!stream_) {
        const ErrorCode errc = ERR_FILESYS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERROR(
            "Write failed. file: \"{}\", msg: {}.", file_.c_str(), get_error_message(errc));
        return errc;
    }

    reset_io_errno();
    const std::size_t written = std::fwrite(str.data(), 1, str.size(), stream_.get());
    const int write_errno = errno;
    if (written != str.size()) {
        const ErrorCode errc = to_error_code_from_io_error(write_errno);
        ORIGIN_DEBUG_ERROR(
            "Write failed. file: \"{}\", msg: {}.", file_.c_str(), get_error_message(errc));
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

    reset_io_errno();
    const int put_rc = std::fputc('\n', stream_.get());
    const int write_errno = errno;
    if (put_rc == EOF) {
        const ErrorCode errc = to_error_code_from_io_error(write_errno);
        ORIGIN_DEBUG_ERROR(
            "Write line failed. file: \"{}\", msg: {}.", file_.c_str(), get_error_message(errc));
        return errc;
    }

    curr_size_++;
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::flush()
{
    std::lock_guard lock(mtx_);
    if (!stream_) {
        const ErrorCode errc = ERR_FILESYS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERROR(
            "Flush failed. file: \"{}\", msg: {}.", file_.c_str(), get_error_message(errc));
        return errc;
    }

    if (const ErrorCode errc = stream_.flush(); errc != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR(
            "Flush failed. file: \"{}\", msg: {}.", file_.c_str(), get_error_message(errc));
        return errc;
    }

    std::uint64_t pos = 0;
    if (const ErrorCode errc = stream_.tell(pos); errc == ERR_COMM_SUCCESS) {
        curr_size_ = static_cast<FileSize>(pos);
    } else {
        curr_size_ = get_file_size_it();
    }
    return ERR_COMM_SUCCESS;
}

FileSize FileWriterImpl::size() const
{
    std::lock_guard lock(mtx_);
    if (stream_) {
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
