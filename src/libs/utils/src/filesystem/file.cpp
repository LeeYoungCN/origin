/**
 * @file file.cpp
 * @brief 文件条目与元数据操作实现。
 */

#include <filesystem>
#include <format>
#include <string>
#include <string_view>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/file_impl.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem {

namespace fs = std::filesystem;

ErrorCode is_file(std::string_view path, bool& out)
{
    constexpr std::string_view kOperation = "Check file";
    const std::string param = format_kv_field("file", path);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::is_file(fs_path, out, param);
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
    const std::string param = format_kv_field("file", path);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::create_file(fs_path, param);
}

ErrorCode delete_file(std::string_view path)
{
    constexpr std::string_view kOperation = "Delete file";
    const std::string param = format_kv_field("file", path);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::delete_file(fs_path, param);
}

ErrorCode copy_file(std::string_view src, std::string_view dest, bool overwrite)
{
    constexpr std::string_view kOperation = "Copy file";
    const std::string param = std::format("{}, {}, {}",
                                          format_kv_field("src", src),
                                          format_kv_field("dest", dest),
                                          format_kv_field("overwrite", overwrite));
    fs::path fs_src;
    fs::path fs_dest;
    if (!detail::utf8_to_path(src, fs_src)) {
        ORIGIN_DEBUG_ERROR("{} failed: src native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(dest, fs_dest)) {
        ORIGIN_DEBUG_ERROR("{} failed: dest native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::copy_file(fs_src, fs_dest, overwrite, param);
}

ErrorCode rename_file(std::string_view src, std::string_view dest, bool overwrite)
{
    constexpr std::string_view kOperation = "Rename file";
    const std::string param = std::format("{}, {}, {}",
                                          format_kv_field("src", src),
                                          format_kv_field("dest", dest),
                                          format_kv_field("overwrite", overwrite));
    fs::path fs_src;
    fs::path fs_dest;
    if (!detail::utf8_to_path(src, fs_src)) {
        ORIGIN_DEBUG_ERROR("{} failed: src native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(dest, fs_dest)) {
        ORIGIN_DEBUG_ERROR("{} failed: dest native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::rename_file(fs_src, fs_dest, overwrite, param);
}

ErrorCode get_file_size(std::string_view path, FileSize& out)
{
    constexpr std::string_view kOperation = "Get file size";
    const std::string param = format_kv_field("file", path);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::get_file_size(fs_path, out, param);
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
    const std::string param = format_kv_field("file", path);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::get_file_modify_time(fs_path, out, param);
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
    const std::string param = format_kv_field("file", path);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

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
