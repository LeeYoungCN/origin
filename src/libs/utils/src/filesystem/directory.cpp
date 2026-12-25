/**
 * @file directory.cpp
 * @brief 目录操作实现。
 */
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <system_error>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/entry_type.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/native/path_platform.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem {
namespace fs = std::filesystem;

namespace {

const char* recursive_mode_str(bool recursive)
{
    return (recursive ? "recursive" : "not recursive");
}

}  // namespace

// ------------------------------ 目录操作接口 ------------------------------

ErrorCode is_directory(std::string_view path, bool& out)
{
    std::string_view operation = "Is directory";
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
    out = type == EntryType::Directory;
    return ERR_COMM_SUCCESS;
}

bool is_directory(std::string_view path)
{
    bool out = false;
    (void)is_directory(path, out);
    return out;
}

ErrorCode create_directory(std::string_view path, bool recursive)
{
    std::string_view operation = "Create directory";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }
    const std::string param =
        std::format("dir: \"{}\", mode: {}", path, recursive_mode_str(recursive));

    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = detail::get_entry_type(fs_path, type);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::Directory) {
        ORIGIN_DEBUG_TRACE("{} success. Already exist. {}", operation, param);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::Nonexistent) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}, type: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_NOT_DIRECTORY),
                           param,
                           get_entry_type_name(type));
        return ERR_FILESYS_NOT_DIRECTORY;
    }

    std::error_code ec;
    if (recursive) {
        (void)fs::create_directories(fs_path, ec);
    } else {
        (void)fs::create_directory(fs_path, ec);
    }
    const ErrorCode err_code = detail::to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", operation, get_error_message(err_code), param);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} success. {}.", operation, param);
    return ERR_COMM_SUCCESS;
}

ErrorCode delete_directory(std::string_view path, bool recursive)
{
    std::string_view operation = "Delete directory";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }
    const std::string param =
        std::format("dir: \"{}\", mode: {}", path, recursive_mode_str(recursive));

    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = detail::get_entry_type(fs_path, type);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::Nonexistent) {
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::Directory) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}, type: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_NOT_DIRECTORY),
                           param,
                           get_entry_type_name(type));
        return ERR_FILESYS_NOT_DIRECTORY;
    }

    std::error_code ec;
    ErrorCode err_code = ERR_COMM_SUCCESS;
    if (recursive) {
        (void)fs::remove_all(fs_path, ec);
        err_code = detail::to_error_code(ec);
    } else {
        err_code = detail::remove_directory_native(fs_path);
    }
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", operation, get_error_message(err_code), param);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} success. {}.", operation, param);
    return ERR_COMM_SUCCESS;
}

}  // namespace origin::filesystem
