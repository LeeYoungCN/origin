/**
 * @file file.cpp
 * @brief 文件操作实现。
 */

#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// NOLINTNEXTLINE(misc-include-cleaner): SDK 窄头文件的平台宏由 windows.h 建立
#include <windows.h>

#include <errhandlingapi.h>
#include <fileapi.h>
#include <minwinbase.h>
#include <minwindef.h>
#include <winnt.h>

#include "origin/common/constants/date_time_constants.h"
#else
#include <chrono>
#endif

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <format>
#include <limits>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/native/file_handle.hpp"
#include "filesystem/detail/path_encoding.hpp"

// 文本模式："w" 覆盖 / "a" 追加 / "r" 读取，Windows 下会做换行符转换。
// 二进制模式："wb" / "ab" / "rb"，避免文本模式处理 0x1A 与 CRLF。

namespace {
namespace fs = std::filesystem;
using namespace origin::filesystem;
#if OS_WINDOWS
using namespace origin::date_time;
#endif  // OS_WINDOWS

ErrorCode check_existing_file(const std::filesystem::path& path,
                              std::string_view operation,
                              std::string_view param)
{
    auto type = EntryType::Unknown;
    if (const ErrorCode error_code = detail::get_entry_type(path, type);
        error_code != ERR_COMM_SUCCESS) {
        return error_code;
    }
    if (type == EntryType::Nonexistent) {
        ORIGIN_DEBUG_ERROR("{} failed. file not found. {}.", operation, param);
        return ERR_FILESYS_NOT_FOUND;
    }

    if (type != EntryType::File) {
        ORIGIN_DEBUG_ERROR(
            "{} failed. file invalid. type: {}. {}.", operation, get_entry_type_name(type), param);
        return ERR_FILESYS_NOT_FILE;
    }

    return ERR_COMM_SUCCESS;
}

ErrorCode check_destination_file(const std::filesystem::path& path,
                                 bool overwrite,
                                 std::string_view operation,
                                 std::string_view param)
{
    auto type = EntryType::Unknown;
    if (const ErrorCode error_code = detail::get_entry_type(path, type);
        error_code != ERR_COMM_SUCCESS) {
        return error_code;
    }

    if (type == EntryType::Nonexistent) {
        return ERR_COMM_SUCCESS;
    }

    if (type != EntryType::File) {
        ORIGIN_DEBUG_ERROR(
            "{} failed. dest invalid. type: {}. {}.", operation, get_entry_type_name(type), param);
        return ERR_FILESYS_NOT_FILE;
    }
    if (!overwrite) {
        ORIGIN_DEBUG_ERROR("{} failed. dest already exist. {}.", operation, param);
        return ERR_FILESYS_ALREADY_EXISTS;
    }

    return ERR_COMM_SUCCESS;
}

// write_text_file 与 write_binary_file 的公共流程。
ErrorCode write_file_impl(std::string_view path,
                          std::string_view content,
                          bool overwrite,
                          bool binary)
{
    const std::string_view operation = binary ? "Write binary file" : "Write text file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    std::string param = std::format(R"(file: "{}", overwrite: {})", path, overwrite);
    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = detail::get_entry_type(fs_path, type);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type != EntryType::Nonexistent && type != EntryType::File) {
        ORIGIN_DEBUG_ERROR(
            "{} failed. file invalid. type: {}. {}.", operation, get_entry_type_name(type), param);
        return ERR_FILESYS_NOT_FILE;
    }

    const char* mode = "w";
    if (binary) {
        mode = overwrite ? "wb" : "ab";
    } else {
        mode = overwrite ? "w" : "a";
    }
    detail::reset_io_errno();
    detail::FileHandle file = detail::open_file(fs_path, mode);
    const int open_errno = errno;
    if (!file) {
        const ErrorCode code = detail::to_error_code_from_io_error(open_errno);
        ORIGIN_DEBUG_ERROR("{} failed to open. {}. {}.", operation, get_error_message(code), param);
        return code;
    }

    if (!content.empty()) {
        detail::reset_io_errno();
        const std::size_t written = std::fwrite(content.data(), 1, content.size(), file.get());
        const int write_errno = errno;
        if (written != content.size()) {
            const ErrorCode code = detail::to_error_code_from_io_error(write_errno);
            ORIGIN_DEBUG_ERROR(
                "{} failed while writing. {}. {}.", operation, get_error_message(code), param);
            return code;
        }
    }

    detail::reset_io_errno();
    const int close_rc = std::fclose(file.release());
    const int close_errno = errno;
    if (close_rc != 0) {
        const ErrorCode code = detail::to_error_code_from_io_error(close_errno);
        ORIGIN_DEBUG_ERROR(
            "{} failed while closing. {}. {}.", operation, get_error_message(code), param);
        return code;
    }

    return ERR_COMM_SUCCESS;
}

void append_read_data(std::string& content, const char* data, std::size_t count)
{
    content.append(data, count);
}

void append_read_data(std::vector<uint8_t>& content, const char* data, std::size_t count)
{
    const auto* begin = reinterpret_cast<const uint8_t*>(data);
    content.insert(content.end(), begin, begin + count);
}

// read_text_file 与 read_binary_file 的公共流程。
template <typename Container>
ErrorCode read_file_impl(std::string_view path,
                         Container& out,
                         bool binary,
                         std::string_view operation)
{
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    std::string param = std::format(R"(file: "{}")", path);
    ErrorCode err_code = check_existing_file(fs_path, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    detail::reset_io_errno();
    detail::FileHandle file = detail::open_file(fs_path, binary ? "rb" : "r");
    const int open_errno = errno;
    if (!file) {
        const ErrorCode code = detail::to_error_code_from_io_error(open_errno);
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", operation, get_error_message(code), param);
        return code;
    }

    // 分块读取，结束后检查错误状态；成功后才写入 out，失败时保持原值。
    Container content;
    char buffer[4096];
    for (;;) {
        detail::reset_io_errno();
        const std::size_t count = std::fread(buffer, 1, sizeof(buffer), file.get());
        const int read_errno = errno;
        if (count > 0) {
            append_read_data(content, buffer, count);
        }
        if (count < sizeof(buffer)) {
            if (std::ferror(file.get()) != 0) {
                err_code = detail::to_error_code_from_io_error(read_errno);
                ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", operation, get_error_message(err_code), param);
                return err_code;
            }
            break;  // EOF
        }
    }

    out = std::move(content);
    return ERR_COMM_SUCCESS;
}

ErrorCode get_file_size_impl(const std::filesystem::path& path,
                             std::string_view param,
                             FileSize& out)
{
    constexpr std::string_view kOperation = "Get file size";
    std::error_code ec;
    const std::uintmax_t raw_size = fs::file_size(path, ec);

    if (const ErrorCode err_code = detail::to_error_code(ec); err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", kOperation, get_error_message(err_code), param);
        return err_code;
    }

    if (raw_size > std::numeric_limits<FileSize>::max()) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. file size out of range. {}.",
                           kOperation,
                           get_error_message(ERR_FILESYS_IO_ERROR),
                           param);
        return ERR_FILESYS_IO_ERROR;
    }

    out = static_cast<FileSize>(raw_size);
    return ERR_COMM_SUCCESS;
}

ErrorCode get_file_modify_time_impl(const std::filesystem::path& path,
                                    std::string_view param,
                                    TimestampMs& out)
{
    constexpr std::string_view kOperation = "Get file modify time";
#if OS_WINDOWS
    WIN32_FILE_ATTRIBUTE_DATA file_attr{};
    if (const BOOL ok =
            GetFileAttributesExW(path.native().c_str(), GetFileExInfoStandard, &file_attr);
        !ok) {
        const ErrorCode err_code = detail::to_error_code(
            std::error_code(static_cast<int>(GetLastError()), std::system_category()));
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", kOperation, get_error_message(err_code), param);
        return err_code;
    }

    const auto [low_date_time, high_date_time] = file_attr.ftLastWriteTime;
    ULARGE_INTEGER ul;
    ul.LowPart = low_date_time;
    ul.HighPart = high_date_time;

    // FILETIME基准：1601-01-01 单位100ns
    // 转毫秒，再减去1601到1970的毫秒差值 11644473600000
    const int64_t total_ms = static_cast<int64_t>(ul.QuadPart) / kHundredNanosecondsPerMillisecond;
    out = total_ms - kWindowsEpochToUnixEpochMs;
#else
    std::error_code ec;
    fs::file_time_type const file_time = fs::last_write_time(path, ec);
    const ErrorCode err_code = detail::to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", kOperation, get_error_message(err_code), param);
        return err_code;
    }
    auto sys_time = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        file_time - std::filesystem::file_time_type::clock::now() +
        std::chrono::system_clock::now());
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(sys_time.time_since_epoch());
    out = static_cast<TimestampMs>(ms.count());
#endif
    return ERR_COMM_SUCCESS;
}
}  // namespace

namespace origin::filesystem {

namespace fs = std::filesystem;

ErrorCode is_file(std::string_view path, bool& out)
{
    std::string_view operation = "Is file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }
    EntryType type = EntryType::Unknown;
    if (const ErrorCode err_code = detail::get_entry_type(fs_path, type);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    out = type == EntryType::File;
    return ERR_COMM_SUCCESS;
}

bool is_file(std::string_view path)
{
    bool out = false;
    (void)is_file(path, out);
    return out;
}

ErrorCode create_file(std::string_view path)
{
    std::string_view operation = "Create file";

    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }
    std::string param = std::format(R"(file: "{}")", path);
    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = detail::get_entry_type(fs_path, type);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::File) {
        ORIGIN_DEBUG_TRACE("{} success. File already exist. {}.", operation, param);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::Nonexistent) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. type: {}, {}.",
                           operation,
                           get_error_message(ERR_FILESYS_NOT_FILE),
                           get_entry_type_name(type),
                           param);
        return ERR_FILESYS_NOT_FILE;
    }

    detail::reset_io_errno();
    detail::FileHandle file = detail::open_file(fs_path, "ab");
    const int open_errno = errno;
    if (file) {
        return ERR_COMM_SUCCESS;
    }
    const ErrorCode code = detail::to_error_code_from_io_error(open_errno);
    ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", operation, get_error_message(code), param);
    return code;
}

ErrorCode delete_file(std::string_view path)
{
    std::string_view operation = "Delete file";

    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    std::string param = std::format(R"(file: "{}")", path);
    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = detail::get_entry_type(fs_path, type);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::Nonexistent) {
        // 删除不存在的文件视为成功（幂等）。
        ORIGIN_DEBUG_TRACE("{} success. {}.", operation, param);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::File) {
        ORIGIN_DEBUG_ERROR(
            "{} failed. {}. {}.", operation, get_error_message(ERR_FILESYS_NOT_FILE), param);
        return ERR_FILESYS_NOT_FILE;
    }

    std::error_code ec;
    fs::remove(fs_path, ec);

    if (ErrorCode err_code = detail::to_error_code(ec); err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", operation, get_error_message(err_code), param);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} success. {}", operation, param);

    return ERR_COMM_SUCCESS;
}

ErrorCode copy_file(std::string_view src, std::string_view dest, bool overwrite)
{
    std::string_view operation = "Copy file";

    fs::path fs_src;
    fs::path fs_dest;
    if (!detail::utf8_to_path(src, fs_src) || !detail::utf8_to_path(dest, fs_dest)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. src size: {}, dest size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           src.size(),
                           dest.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    std::string param =
        std::format(R"(src: "{}", dest: "{}", overwrite: {})", src, dest, overwrite);

    ErrorCode err_code = check_existing_file(fs_src, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    err_code = check_destination_file(fs_dest, overwrite, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    fs::copy_options const option =
        (overwrite ? fs::copy_options::overwrite_existing : fs::copy_options::none);

    std::error_code ec;
    fs::copy_file(fs_src, fs_dest, option, ec);
    err_code = detail::to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", operation, get_error_message(err_code), param);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} success. {}.", operation, param);
    return ERR_COMM_SUCCESS;
}

ErrorCode rename_file(std::string_view src, std::string_view dest, bool overwrite)
{
    std::string_view operation = "Rename file";

    fs::path fs_src;
    fs::path fs_dest;
    if (!detail::utf8_to_path(src, fs_src) || !detail::utf8_to_path(dest, fs_dest)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. src size: {}, dest size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           src.size(),
                           dest.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    std::string param =
        std::format(R"(src: "{}", dest: "{}", overwrite: {})", src, dest, overwrite);

    ErrorCode err_code = check_existing_file(fs_src, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    err_code = check_destination_file(fs_dest, overwrite, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    std::error_code ec;
    fs::rename(fs_src, fs_dest, ec);
    err_code = detail::to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", operation, get_error_message(err_code), param);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} success. {}.", operation, param);
    return ERR_COMM_SUCCESS;
}

ErrorCode read_text_file(std::string_view path, std::string& out)
{
    return read_file_impl(path, out, false, "Read text file");
}

std::string read_text_file(std::string_view path)
{
    std::string out;
    (void)read_text_file(path, out);
    return out;
}

ErrorCode read_binary_file(std::string_view path, std::vector<uint8_t>& out)
{
    return read_file_impl(path, out, true, "Read binary file");
}

std::vector<uint8_t> read_binary_file(std::string_view path)
{
    std::vector<uint8_t> out;
    (void)read_binary_file(path, out);
    return out;
}

ErrorCode write_text_file(std::string_view path, std::string_view content, bool overwrite)
{
    return write_file_impl(path, content, overwrite, false);
}

ErrorCode write_binary_file(std::string_view path, std::string_view content, bool overwrite)
{
    return write_file_impl(path, content, overwrite, true);
}

ErrorCode get_file_size(std::string_view path, FileSize& out)
{
    constexpr std::string_view kOperation = "Get file size";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           kOperation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    const std::string param = std::format(R"(file: "{}")", path);
    if (const ErrorCode file_code = check_existing_file(fs_path, kOperation, param);
        file_code != ERR_COMM_SUCCESS) {
        return file_code;
    }

    return get_file_size_impl(fs_path, param, out);
}

FileSize get_file_size(std::string_view path)
{
    FileSize out = 0;
    (void)get_file_size(path, out);
    return out;
}

ErrorCode get_file_modify_time(std::string_view path, TimestampMs& out)
{
    constexpr std::string_view kOperation = "Get file modify time";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           kOperation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }
    const std::string param = std::format(R"(file: "{}")", path);
    if (const ErrorCode file_code = check_existing_file(fs_path, kOperation, param);
        file_code != ERR_COMM_SUCCESS) {
        return file_code;
    }

    return get_file_modify_time_impl(fs_path, param, out);
}

TimestampMs get_file_modify_time(std::string_view path)
{
    TimestampMs out = 0;
    (void)get_file_modify_time(path, out);
    return out;
}

ErrorCode get_file_info(std::string_view path, FileInfo& out)
{
    constexpr std::string_view kOperation = "Get file info";

    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           kOperation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    const std::string param = std::format(R"(file: "{}")", path);
    ErrorCode err_code = ERR_COMM_SUCCESS;
    FileInfo file_info{};
    file_info.path = path;
    if (err_code = detail::get_entry_type(fs_path, file_info.type); err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    if (file_info.type == EntryType::Nonexistent) {
        ORIGIN_DEBUG_ERROR("{} failed. file not found. {}.",
                           kOperation,
                           get_error_message(ERR_FILESYS_NOT_FOUND),
                           param);
        return ERR_FILESYS_NOT_FOUND;
    }

    if (file_info.type != EntryType::File) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. type: {}. {}.",
                           kOperation,
                           get_entry_type_name(file_info.type),
                           get_error_message(ERR_FILESYS_NOT_FILE),
                           param);
        return ERR_FILESYS_NOT_FILE;
    }

    if (err_code = get_file_size_impl(fs_path, param, file_info.size);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    if (err_code = get_file_modify_time_impl(fs_path, param, file_info.modify_time);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    out = file_info;
    return ERR_COMM_SUCCESS;
}

FileInfo get_file_info(std::string_view path)
{
    FileInfo out{};
    (void)get_file_info(path, out);
    return out;
}

}  // namespace origin::filesystem
