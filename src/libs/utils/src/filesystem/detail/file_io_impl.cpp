/**
 * @file file_io_impl.cpp
 * @brief 内部文件读写操作的实现。
 */
#include "filesystem/detail/file_io_impl.hpp"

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
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/file_impl.hpp"
#include "filesystem/detail/log_format.hpp"
#include "filesystem/detail/native/file_handle.hpp"

// 文本模式："w" 覆盖 / "a" 追加 / "r" 读取，Windows 下会做换行符转换。
// 二进制模式："wb" / "ab" / "rb"，避免文本模式处理 0x1A 与 CRLF。

namespace origin::filesystem::detail {
namespace {
void append_read_data(std::string& content, const char* data, std::size_t count)
{
    content.append(data, count);
}

void append_read_data(std::vector<std::uint8_t>& content, const char* data, std::size_t count)
{
    const auto* begin = reinterpret_cast<const std::uint8_t*>(data);
    content.insert(content.end(), begin, begin + count);
}

// read_text_file 与 read_binary_file 的公共流程。
template <typename Container>
ErrorCode read_file_impl(const std::filesystem::path& fs_path,
                         Container& out,
                         bool binary,
                         std::string_view operation,
                         std::string_view context)
{
    if (const ErrorCode err_code = check_source_file(fs_path, operation, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    reset_io_errno();
    FileHandle file = open_file(fs_path, binary ? "rb" : "r");
    const int open_errno = errno;
    if (!file) {
        const ErrorCode err_code = to_error_code_from_io_error(open_errno);
        ORIGIN_DEBUG_ERROR("{} failed: open failed. {}, {}. {}.",
                           operation,
                           format_error_code_name(err_code),
                           format_io_error_fields(open_errno),
                           context);
        return err_code;
    }

    // 分块读取，结束后检查错误状态；成功后才写入 out，失败时保持原值。
    Container content;
    char buffer[4096];
    for (;;) {
        reset_io_errno();
        const std::size_t count = std::fread(buffer, 1, sizeof(buffer), file.get());
        const int read_errno = errno;
        if (count > 0) {
            append_read_data(content, buffer, count);
        }
        if (count < sizeof(buffer)) {
            if (std::ferror(file.get()) != 0) {
                const ErrorCode err_code = to_error_code_from_io_error(read_errno);
                ORIGIN_DEBUG_ERROR("{} failed: read failed. {}, {}. {}.",
                                   operation,
                                   format_error_code_name(err_code),
                                   format_io_error_fields(read_errno),
                                   context);
                return err_code;
            }
            break;  // EOF
        }
    }

    out = std::move(content);
    return ERR_COMM_SUCCESS;
}

// write_text_file 与 write_binary_file 的公共流程。
ErrorCode write_file_impl(const std::filesystem::path& fs_path,
                          std::string_view content,
                          bool overwrite,
                          bool binary,
                          std::string_view operation,
                          std::string_view context)
{
    EntryType type = EntryType::Unknown;
    if (const ErrorCode err_code = get_entry_type(fs_path, type, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    if (type != EntryType::Nonexistent && type != EntryType::File) {
        ORIGIN_DEBUG_ERROR("{} failed: target is not a file. {}. {}, {}.",
                           operation,
                           format_error_code_name(ERR_FILESYS_NOT_FILE),
                           format_kv_field("type", get_entry_type_name(type)),
                           context);
        return ERR_FILESYS_NOT_FILE;
    }

    const char* mode = "w";
    if (binary) {
        mode = overwrite ? "wb" : "ab";
    } else {
        mode = overwrite ? "w" : "a";
    }
    reset_io_errno();
    FileHandle file = open_file(fs_path, mode);
    const int open_errno = errno;
    if (!file) {
        const ErrorCode err_code = to_error_code_from_io_error(open_errno);
        ORIGIN_DEBUG_ERROR("{} failed: open failed. {}, {}. {}.",
                           operation,
                           format_error_code_name(err_code),
                           format_io_error_fields(open_errno),
                           context);
        return err_code;
    }

    if (!content.empty()) {
        reset_io_errno();
        const std::size_t written = std::fwrite(content.data(), 1, content.size(), file.get());
        const int write_errno = errno;
        if (written != content.size()) {
            const ErrorCode err_code = to_error_code_from_io_error(write_errno);
            ORIGIN_DEBUG_ERROR("{} failed: write failed. {}, {}. {}.",
                               operation,
                               format_error_code_name(err_code),
                               format_io_error_fields(write_errno),
                               context);
            return err_code;
        }
    }

    reset_io_errno();
    const int close_rc = std::fclose(file.release());
    const int close_errno = errno;
    if (close_rc != 0) {
        const ErrorCode err_code = to_error_code_from_io_error(close_errno);
        ORIGIN_DEBUG_ERROR("{} failed: close failed. {}, {}. {}.",
                           operation,
                           format_error_code_name(err_code),
                           format_io_error_fields(close_errno),
                           context);
        return err_code;
    }

    return ERR_COMM_SUCCESS;
}

std::string format_write_context(const std::filesystem::path& fs_path, bool overwrite)
{
    return std::format(
        "{}, {}", format_path_field("file", fs_path), format_kv_field("overwrite", overwrite));
}
}  // namespace

ErrorCode read_text_file(const std::filesystem::path& fs_path,
                         std::string& out,
                         std::string_view param)
{
    constexpr std::string_view kOperation = "Read text file";
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);
    return read_file_impl(fs_path, out, false, kOperation, context);
}

ErrorCode read_binary_file(const std::filesystem::path& fs_path,
                           std::vector<std::uint8_t>& out,
                           std::string_view param)
{
    constexpr std::string_view kOperation = "Read binary file";
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);
    return read_file_impl(fs_path, out, true, kOperation, context);
}

ErrorCode write_text_file(const std::filesystem::path& fs_path,
                          std::string_view content,
                          bool overwrite,
                          std::string_view param)
{
    constexpr std::string_view kOperation = "Write text file";
    const std::string context =
        param.empty() ? format_write_context(fs_path, overwrite) : std::string(param);
    return write_file_impl(fs_path, content, overwrite, false, kOperation, context);
}

ErrorCode write_binary_file(const std::filesystem::path& fs_path,
                            std::string_view content,
                            bool overwrite,
                            std::string_view param)
{
    constexpr std::string_view kOperation = "Write binary file";
    const std::string context =
        param.empty() ? format_write_context(fs_path, overwrite) : std::string(param);
    return write_file_impl(fs_path, content, overwrite, true, kOperation, context);
}

}  // namespace origin::filesystem::detail
