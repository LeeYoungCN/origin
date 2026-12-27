/**
 * @file directory_impl.cpp
 * @brief 内部目录操作的实现。
 */
#include "filesystem/detail/directory_impl.hpp"

#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <system_error>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/log_format.hpp"
#include "filesystem/detail/native/path_platform.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace fs = std::filesystem;

namespace origin::filesystem::detail {
namespace {
std::string format_directory_path_param(const std::filesystem::path& fs_path, bool recursive)
{
    std::string directory_text;
    if (!path_to_utf8(fs_path, directory_text)) {
        directory_text = "<invalid path>";
    }
    return std::format("{}, {}",
                       format_kv_field("directory", directory_text),
                       format_kv_field("recursive", recursive));
}
}  // namespace

ErrorCode is_directory(const std::filesystem::path& fs_path, bool& out, std::string_view param)
{
    const std::string context =
        param.empty() ? format_path_field("directory", fs_path) : std::string(param);
    EntryType type = EntryType::Unknown;
    if (const ErrorCode err_code = get_entry_type(fs_path, type, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    out = type == EntryType::Directory;
    return ERR_COMM_SUCCESS;
}

ErrorCode create_directory(const std::filesystem::path& fs_path,
                           bool recursive,
                           std::string_view param)
{
    constexpr std::string_view kOperation = "Create directory";
    const std::string context =
        param.empty() ? format_directory_path_param(fs_path, recursive) : std::string(param);

    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = get_entry_type(fs_path, type, context);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::Directory) {
        ORIGIN_DEBUG_TRACE("{} succeeded. Directory already exists. {}.", kOperation, context);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::Nonexistent) {
        ORIGIN_DEBUG_ERROR("{} failed: target is not a directory. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_NOT_DIRECTORY),
                           format_kv_field("type", get_entry_type_name(type)),
                           context);
        return ERR_FILESYS_NOT_DIRECTORY;
    }

    std::error_code ec;
    if (recursive) {
        (void)fs::create_directories(fs_path, ec);
    } else {
        (void)fs::create_directory(fs_path, ec);
    }
    const ErrorCode err_code = to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        const std::string_view reason =
            recursive ? "create_directories failed" : "create_directory failed";
        ORIGIN_DEBUG_ERROR("{} failed: {}. {}, {}. {}.",
                           kOperation,
                           reason,
                           format_error_code_name(err_code),
                           format_system_error_fields(ec),
                           context);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, context);
    return ERR_COMM_SUCCESS;
}

ErrorCode delete_directory(const std::filesystem::path& fs_path,
                           bool recursive,
                           std::string_view param)
{
    constexpr std::string_view kOperation = "Delete directory";
    const std::string context =
        param.empty() ? format_directory_path_param(fs_path, recursive) : std::string(param);

    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = get_entry_type(fs_path, type, context);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::Nonexistent) {
        ORIGIN_DEBUG_TRACE("{} succeeded. Directory not found. {}.", kOperation, context);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::Directory) {
        ORIGIN_DEBUG_ERROR("{} failed: target is not a directory. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_NOT_DIRECTORY),
                           format_kv_field("type", get_entry_type_name(type)),
                           context);
        return ERR_FILESYS_NOT_DIRECTORY;
    }

    std::error_code ec;
    if (recursive) {
        (void)fs::remove_all(fs_path, ec);
    } else {
        ec = remove_directory_native(fs_path);
    }
    const ErrorCode err_code = to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        const std::string_view reason =
            recursive ? "remove_all failed" : "remove_directory_native failed";
        ORIGIN_DEBUG_ERROR("{} failed: {}. {}, {}. {}.",
                           kOperation,
                           reason,
                           format_error_code_name(err_code),
                           format_system_error_fields(ec),
                           context);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, context);
    return ERR_COMM_SUCCESS;
}
}  // namespace origin::filesystem::detail
