/**
 * @file file_io.cpp
 * @brief 文件读写公共入口实现。
 */

#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/error_code_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/file_io_impl.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem {

namespace fs = std::filesystem;

namespace {
std::string format_write_param(std::string_view path, bool overwrite)
{
    return std::format("{}, {}",
                       format_kv_field("file", path),
                       format_kv_field("overwrite", overwrite));
}
}  // namespace

ErrorCode read_text_file(std::string_view path, std::string& out)
{
    constexpr std::string_view kOperation = "Read text file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::read_text_file(fs_path, out, format_kv_field("file", path));
}

std::string read_text_file(std::string_view path)
{
    std::string out;
    (void)read_text_file(path, out);
    return out;
}

ErrorCode read_binary_file(std::string_view path, std::vector<uint8_t>& out)
{
    constexpr std::string_view kOperation = "Read binary file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::read_binary_file(fs_path, out, format_kv_field("file", path));
}

std::vector<uint8_t> read_binary_file(std::string_view path)
{
    std::vector<uint8_t> out;
    (void)read_binary_file(path, out);
    return out;
}

ErrorCode write_text_file(std::string_view path, std::string_view content, bool overwrite)
{
    constexpr std::string_view kOperation = "Write text file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::write_text_file(
        fs_path, content, overwrite, format_write_param(path, overwrite));
}

ErrorCode write_binary_file(std::string_view path, std::string_view content, bool overwrite)
{
    constexpr std::string_view kOperation = "Write binary file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path_size", path.size()));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::write_binary_file(
        fs_path, content, overwrite, format_write_param(path, overwrite));
}

}  // namespace origin::filesystem
