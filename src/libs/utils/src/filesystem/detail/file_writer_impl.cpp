/**
 * @file file_writer_impl.cpp
 * @brief file_writer_impl 实现。
 */
#include "filesystem/detail/file_writer_impl.hpp"

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <format>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/directory_impl.hpp"
#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/file_impl.hpp"
#include "filesystem/detail/log_format.hpp"
#include "filesystem/detail/native/file_handle.hpp"
#include "filesystem/detail/path_encoding.hpp"
#include "filesystem/detail/path_impl.hpp"

namespace origin::filesystem::detail {
constexpr std::string_view kConstructOperation = "Construct FileWriter";
constexpr std::string_view kOpenFileOperation = "FileWriter open file";
constexpr std::string_view kCloseFileOperation = "FileWriter close file";
constexpr std::string_view kReopenOperation = "FileWriter reopen";
constexpr std::string_view kWriteOperation = "FileWriter write";
constexpr std::string_view kWriteLineOperation = "FileWriter write line";
constexpr std::string_view kFlushOperation = "FileWriter flush";

namespace {
constexpr bool is_invalid_argument_error(const ErrorCode err_code) noexcept
{
    return err_code == ERR_COMM_PARAM_EMPTY || err_code == ERR_COMM_PARAM_INVALID ||
           err_code == ERR_FILESYS_PATH_INVALID || err_code == ERR_FILESYS_PATH_UTF8_INVALID;
}
}  // namespace

#define CONSTRUCT_LOG_AND_THROW(reason, err_code, param)                                \
    do {                                                                                \
        const ErrorCode construct_err_code = (err_code);                                \
        const std::string log = std::format("{} failed: {}. {}. {}.",                   \
                                            kConstructOperation,                        \
                                            (reason),                                   \
                                            format_error_code_name(construct_err_code), \
                                            (param));                                   \
        ORIGIN_DEBUG_ERROR(log);                                                        \
        if (is_invalid_argument_error(construct_err_code)) {                            \
            throw std::invalid_argument(log);                                           \
        }                                                                               \
        throw std::runtime_error(log);                                                  \
    } while (0)

#define OPEN_FILE_ERROR_LOG(reason, err_code, param)         \
    do {                                                     \
        ORIGIN_DEBUG_ERROR("{} failed: {}. {}. {}.",         \
                           kOpenFileOperation,               \
                           (reason),                         \
                           format_error_code_name(err_code), \
                           (param));                         \
    } while (0)

FileWriterImpl::FileWriterImpl(std::string_view file, bool overwrite)
    : param_(format_kv_field("file", file))
{
    if (file.empty()) {
        CONSTRUCT_LOG_AND_THROW("file name is empty", ERR_COMM_PARAM_EMPTY, param_);
    }

    if (!utf8_to_path(file, fs_file_)) {
        CONSTRUCT_LOG_AND_THROW(
            "file native path conversion failed", ERR_FILESYS_PATH_UTF8_INVALID, param_);
    }

    if (const ErrorCode err_code = make_absolute_path(fs_file_, fs_file_, param_);
        err_code != ERR_COMM_SUCCESS) {
        CONSTRUCT_LOG_AND_THROW("absolute path resolution failed", err_code, param_);
    }

    if (!path_to_utf8(fs_file_, file_)) {
        CONSTRUCT_LOG_AND_THROW(
            "file UTF-8 conversion failed", ERR_FILESYS_PATH_ENCODE_FAILED, param_);
    }
    // 后续步骤与运行期日志统一使用绝对路径定位，保证与真实操作对象一致。
    param_ = format_kv_field("file", file_);

    EntryType type = EntryType::Unknown;
    if (const ErrorCode err_code = get_entry_type(fs_file_, type, param_);
        err_code != ERR_COMM_SUCCESS) {
        CONSTRUCT_LOG_AND_THROW("entry type query failed", err_code, param_);
    }

    if (type != EntryType::File && type != EntryType::Nonexistent) {
        CONSTRUCT_LOG_AND_THROW(
            "target is not a file",
            ERR_FILESYS_NOT_FILE,
            std::format("{}, {}", format_kv_field("type", get_entry_type_name(type)), param_));
    }

    if (const ErrorCode err_code = create_directory(fs_file_.parent_path(), true, param_);
        err_code != ERR_COMM_SUCCESS) {
        CONSTRUCT_LOG_AND_THROW("directory creation failed", err_code, param_);
    }

    if (const ErrorCode err_code = open_it(overwrite); err_code != ERR_COMM_SUCCESS) {
        CONSTRUCT_LOG_AND_THROW("file open failed", err_code, param_);
    }
}
#undef CONSTRUCT_LOG_AND_THROW

ErrorCode FileWriterImpl::close_it()
{
    if (!stream_) {
        ORIGIN_DEBUG_TRACE("{} succeeded. Already closed. {}.", kCloseFileOperation, param_);
        return ERR_COMM_SUCCESS;
    }

    reset_io_errno();
    const int close_rc = std::fclose(stream_.release());
    const int close_errno = errno;
    curr_size_ = 0;
    if (close_rc != 0) {
        const ErrorCode err_code = to_error_code_from_io_error(close_errno);
        ORIGIN_DEBUG_ERROR("{} failed: fclose failed. {}, {}. {}.",
                           kCloseFileOperation,
                           format_error_code_name(err_code),
                           format_io_error_fields(close_errno),
                           param_);
        return err_code;
    }

    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kCloseFileOperation, param_);
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::open_it(bool overwrite)
{
    const char* mode = overwrite ? "wb" : "ab";
    const std::string context =
        std::format("{}, {}", param_, format_kv_field("overwrite", overwrite));

    reset_io_errno();
    stream_ = open_file(fs_file_, mode);
    const int open_errno = errno;

    if (!stream_) {
        const ErrorCode err_code = to_error_code_from_io_error(open_errno);
        OPEN_FILE_ERROR_LOG("fopen failed",
                            err_code,
                            std::format("{}, {}", context, format_io_error_fields(open_errno)));
        return err_code;
    }

    // 追加模式打开时 CRT 初始位置在文件开头，统一定位到末尾，保证 tell() 即文件大小。
    if (const ErrorCode err_code = stream_.seek(0, SeekOrigin::End); err_code != ERR_COMM_SUCCESS) {
        OPEN_FILE_ERROR_LOG("seek failed", err_code, context);
        return err_code;
    }

    std::uint64_t pos = 0;
    if (const ErrorCode err_code = stream_.tell(pos); err_code != ERR_COMM_SUCCESS) {
        OPEN_FILE_ERROR_LOG("tell failed", err_code, context);
        return err_code;
    }
    curr_size_ = static_cast<FileSize>(pos);

    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOpenFileOperation, context);
    return ERR_COMM_SUCCESS;
}

FileSize FileWriterImpl::get_file_size_it() const
{
    FileSize out = 0;
    (void)get_file_size(fs_file_, out, param_);
    return out;
}

ErrorCode FileWriterImpl::reopen(bool overwrite)
{
    std::lock_guard lock(mtx_);
    (void)close_it();

    // close 失败时旧流状态不可信，丢弃后强制重新关联；close 错误只记录，不阻断恢复。
    stream_.reset();
    if (const ErrorCode err_code = open_it(overwrite); err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: file open failed. {}. {}, {}.",
                           kReopenOperation,
                           format_error_code_name(err_code),
                           param_,
                           format_kv_field("overwrite", overwrite));
        return err_code;
    }
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::close()
{
    std::lock_guard lock(mtx_);
    return close_it();
}

ErrorCode FileWriterImpl::write_it(std::string_view operation, std::string_view str)
{
    reset_io_errno();
    const std::size_t written = std::fwrite(str.data(), 1, str.size(), stream_.get());
    const int write_errno = errno;
    if (written != str.size()) {
        const ErrorCode err_code = to_error_code_from_io_error(write_errno);
        ORIGIN_DEBUG_ERROR("{} failed: fwrite failed. {}, {}. {}.",
                           operation,
                           format_error_code_name(err_code),
                           format_io_error_fields(write_errno),
                           param_);
        return err_code;
    }

    curr_size_ += str.size();
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::write(std::string_view str)
{
    std::lock_guard lock(mtx_);
    if (!stream_) {
        const ErrorCode err_code = ERR_FILESYS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERROR("{} failed: file not open. {}. {}.",
                           kWriteOperation,
                           format_error_code_name(err_code),
                           param_);
        return err_code;
    }

    return write_it(kWriteOperation, str);
}

ErrorCode FileWriterImpl::write_line(std::string_view str)
{
    std::lock_guard lock(mtx_);
    if (!stream_) {
        const ErrorCode err_code = ERR_FILESYS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERROR("{} failed: file not open. {}. {}.",
                           kWriteLineOperation,
                           format_error_code_name(err_code),
                           param_);
        return err_code;
    }

    if (const ErrorCode err_code = write_it(kWriteLineOperation, str);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    reset_io_errno();
    const int put_rc = std::fputc('\n', stream_.get());
    const int write_errno = errno;
    if (put_rc == EOF) {
        const ErrorCode err_code = to_error_code_from_io_error(write_errno);
        ORIGIN_DEBUG_ERROR("{} failed: fputc failed. {}, {}. {}.",
                           kWriteLineOperation,
                           format_error_code_name(err_code),
                           format_io_error_fields(write_errno),
                           param_);
        return err_code;
    }

    curr_size_++;
    return ERR_COMM_SUCCESS;
}

ErrorCode FileWriterImpl::flush()
{
    std::lock_guard lock(mtx_);
    if (!stream_) {
        const ErrorCode err_code = ERR_FILESYS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERROR("{} failed: file not open. {}. {}.",
                           kFlushOperation,
                           format_error_code_name(err_code),
                           param_);
        return err_code;
    }

    if (const ErrorCode err_code = stream_.flush(); err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: fflush failed. {}. {}.",
                           kFlushOperation,
                           format_error_code_name(err_code),
                           param_);
        return err_code;
    }

    std::uint64_t pos = 0;
    if (const ErrorCode err_code = stream_.tell(pos); err_code == ERR_COMM_SUCCESS) {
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

    return get_file_size_it();
}

std::string FileWriterImpl::full_path() const
{
    return file_;
}

#undef OPEN_FILE_ERROR_LOG

}  // namespace origin::filesystem::detail
