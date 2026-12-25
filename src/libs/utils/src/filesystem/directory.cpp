/**
 * @file directory.cpp
 * @brief 目录操作实现。
 */
#include <filesystem>
#include <format>
#include <string>
#include <string_view>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/error_code_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/directory_impl.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem {
namespace fs = std::filesystem;

namespace {
std::string format_directory_param(std::string_view path, bool recursive)
{
    return std::format(
        R"({}, {})", format_kv_field("directory", path), format_kv_field("recursive", recursive));
}
}  // namespace

// ------------------------------ 目录操作接口 ------------------------------

ErrorCode is_directory(std::string_view path, bool& out)
{
    constexpr std::string_view kOperation = "Is directory";
    if (path.empty()) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_COMM_PARAM_EMPTY),
                           format_kv_field("directory", path));
        return ERR_COMM_PARAM_EMPTY;
    }

    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::is_directory(fs_path, out, format_kv_field("directory", path));
}

bool is_directory(std::string_view path)
{
    bool out = false;
    (void)is_directory(path, out);
    return out;
}

ErrorCode create_directory(std::string_view path, bool recursive)
{
    constexpr std::string_view kOperation = "Create directory";
    if (path.empty()) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_COMM_PARAM_EMPTY),
                           format_kv_field("directory", path));
        return ERR_COMM_PARAM_EMPTY;
    }

    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::create_directory(fs_path, recursive, format_directory_param(path, recursive));
}

ErrorCode delete_directory(std::string_view path, bool recursive)
{
    constexpr std::string_view kOperation = "Delete directory";
    if (path.empty()) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_COMM_PARAM_EMPTY),
                           format_kv_field("directory", path));
        return ERR_COMM_PARAM_EMPTY;
    }

    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::delete_directory(fs_path, recursive, format_directory_param(path, recursive));
}

}  // namespace origin::filesystem
