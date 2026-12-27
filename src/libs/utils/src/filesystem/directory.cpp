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
    constexpr std::string_view kOperation = "Check directory";
    if (path.empty()) {
        ORIGIN_DEBUG_ERROR("{} failed: directory is empty. {}.",
                           kOperation,
                           format_error_code_name(ERR_COMM_PARAM_EMPTY));
        return ERR_COMM_PARAM_EMPTY;
    }

    const std::string param = format_kv_field("directory", path);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::is_directory(fs_path, out, param);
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
        ORIGIN_DEBUG_ERROR("{} failed: directory is empty. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_COMM_PARAM_EMPTY),
                           format_kv_field("recursive", recursive));
        return ERR_COMM_PARAM_EMPTY;
    }

    const std::string param = format_directory_param(path, recursive);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::create_directory(fs_path, recursive, param);
}

ErrorCode delete_directory(std::string_view path, bool recursive)
{
    constexpr std::string_view kOperation = "Delete directory";
    if (path.empty()) {
        ORIGIN_DEBUG_ERROR("{} failed: directory is empty. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_COMM_PARAM_EMPTY),
                           format_kv_field("recursive", recursive));
        return ERR_COMM_PARAM_EMPTY;
    }

    const std::string param = format_directory_param(path, recursive);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::delete_directory(fs_path, recursive, param);
}

}  // namespace origin::filesystem
