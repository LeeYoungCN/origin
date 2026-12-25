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
