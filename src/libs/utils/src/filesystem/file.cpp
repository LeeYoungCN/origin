/**
 * @file file.cpp
 * @brief 文件操作实现。
 */

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/file_impl.hpp"
#include "filesystem/detail/native/file_handle.hpp"
#include "filesystem/detail/path_encoding.hpp"

// 文本模式："w" 覆盖 / "a" 追加 / "r" 读取，Windows 下会做换行符转换。
// 二进制模式："wb" / "ab" / "rb"，避免文本模式处理 0x1A 与 CRLF。

namespace {
namespace fs = std::filesystem;
using namespace origin::filesystem;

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
                ORIGIN_DEBUG_ERROR(
                    "{} failed. {}. {}.", operation, get_error_message(err_code), param);
                return err_code;
            }
            break;  // EOF
        }
    }

    out = std::move(content);
    return ERR_COMM_SUCCESS;
}
}  // namespace

namespace origin::filesystem {

namespace fs = std::filesystem;

ErrorCode is_file(std::string_view path, bool& out)
{
    constexpr std::string_view kOperation = "Is file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::is_file(fs_path, out, format_kv_field("file", path));
}

bool is_file(std::string_view path)
{
    bool out = false;
    (void)is_file(path, out);
    return out;
}

ErrorCode create_file(std::string_view path)
{
    constexpr std::string_view kOperation = "Create file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::create_file(fs_path, format_kv_field("file", path));
}

ErrorCode delete_file(std::string_view path)
{
    constexpr std::string_view kOperation = "Delete file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::delete_file(fs_path, format_kv_field("file", path));
}

ErrorCode copy_file(std::string_view src, std::string_view dest, bool overwrite)
{
    constexpr std::string_view kOperation = "Copy file";
    fs::path fs_src;
    fs::path fs_dest;
    if (!detail::utf8_to_path(src, fs_src)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("src_size", src.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(dest, fs_dest)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("dest_size", dest.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    const std::string param = std::format("{}, {}, {}",
                                          format_kv_field("src", src),
                                          format_kv_field("dest", dest),
                                          format_kv_field("overwrite", overwrite));
    return detail::copy_file(fs_src, fs_dest, overwrite, param);
}

ErrorCode rename_file(std::string_view src, std::string_view dest, bool overwrite)
{
    constexpr std::string_view kOperation = "Rename file";
    fs::path fs_src;
    fs::path fs_dest;
    if (!detail::utf8_to_path(src, fs_src)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("src_size", src.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(dest, fs_dest)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("dest_size", dest.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    const std::string param = std::format("{}, {}, {}",
                                          format_kv_field("src", src),
                                          format_kv_field("dest", dest),
                                          format_kv_field("overwrite", overwrite));

    return detail::rename_file(fs_src, fs_dest, overwrite, param);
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
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::get_file_size(fs_path, out, format_kv_field("file", path));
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
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::get_file_modify_time(fs_path, out, format_kv_field("file", path));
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
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    const std::string param = format_kv_field("file", path);
    if (const ErrorCode err_code = detail::get_file_info(fs_path, out, param);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    out.path = std::string(path);
    return ERR_COMM_SUCCESS;
}

FileInfo get_file_info(std::string_view path)
{
    FileInfo out{};
    (void)get_file_info(path, out);
    return out;
}

}  // namespace origin::filesystem
