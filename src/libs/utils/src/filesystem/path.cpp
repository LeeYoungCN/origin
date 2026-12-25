/**
 * @file path.cpp
 * @brief 路径操作实现。
 */
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/native/path_platform.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem {
namespace fs = std::filesystem;

// ------------------------------ 系统路径接口 ------------------------------

ErrorCode get_current_working_dir(std::string& out)
{
    std::error_code ec;
    const fs::path cwd = fs::current_path(ec);
    std::string_view operation = "Get current working directory";
    if (ErrorCode err = detail::to_error_code(ec); err != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}.", operation, get_error_message(err));
        return err;
    }
    std::string result;
    if (!detail::path_to_utf8(cwd, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. native path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED),
                           cwd.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    return ERR_COMM_SUCCESS;
}

std::string get_current_working_dir()
{
    std::string out;
    (void)get_current_working_dir(out);
    return out;
}

// ------------------------------ 路径处理接口 ------------------------------
ErrorCode join_paths(const std::vector<std::string>& parts, std::string& out)
{
    if (parts.empty()) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }
    std::string_view operation = "Join paths";
    fs::path combine;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (parts[i].empty()) {
            continue;
        }
        fs::path tmp;
        if (!detail::utf8_to_path(parts[i], tmp)) {
            ORIGIN_DEBUG_ERROR("{} failed. {}. idx: {}, size: {}.",
                               operation,
                               get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                               i,
                               parts[i].size());
            return ERR_FILESYS_PATH_UTF8_INVALID;
        }
        combine /= tmp;
    }
    std::string result;
    if (!detail::path_to_utf8(combine, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. parts: {}, native path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED),
                           parts.size(),
                           combine.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", operation, out);
    return ERR_COMM_SUCCESS;
}

std::string join_paths(const std::vector<std::string>& parts)
{
    std::string out;
    (void)join_paths(parts, out);
    return out;
}

ErrorCode normalize_path(std::string_view path, std::string& out)
{
    if (path.empty()) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }
    std::string_view operation = "Normalize path";
    fs::path raw;
    if (!detail::utf8_to_path(path, raw)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    const fs::path p = detail::normalize_native(raw);
    std::string result;
    if (!detail::path_to_utf8(p, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}, native path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED),
                           path.size(),
                           p.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", operation, out);
    return ERR_COMM_SUCCESS;
}

std::string normalize_path(std::string_view path)
{
    std::string out;
    (void)normalize_path(path, out);
    return out;
}

ErrorCode make_absolute_path(std::string_view rel_path, std::string_view base_dir, std::string& out)
{
    if (rel_path.empty() && base_dir.empty()) {
        return get_current_working_dir(out);
    }
    std::string_view operation = "Make absolute path";
    fs::path fs_rel;
    fs::path fs_base;

    if (!detail::utf8_to_path(rel_path, fs_rel)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. rel_path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           rel_path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(base_dir, fs_base)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. base_dir size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           base_dir.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_combined;

    if (rel_path.empty()) {
        fs_combined = fs_base;
    } else if (detail::is_platform_absolute(fs_rel) || fs_rel.has_root_name() ||
               fs_rel.has_root_directory()) {
        fs_combined = fs_rel;
    } else {
        fs_combined = fs_base / fs_rel;
    }

    fs::path fs_result;
    const ErrorCode err_code = detail::absolute_native(fs_combined, fs_result);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. rel_path size: {}, base_dir size: {}.",
                           operation,
                           get_error_message(err_code),
                           rel_path.size(),
                           base_dir.size());
        return err_code;
    }
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERROR(
            "{} failed. {}. rel_path size: {}, base_dir size: {}, native path size: {}.",
            operation,
            get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED),
            rel_path.size(),
            base_dir.size(),
            fs_result.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", operation, out);
    return ERR_COMM_SUCCESS;
}

ErrorCode make_absolute_path(std::string_view rel_path, std::string& out)
{
    return make_absolute_path(rel_path, "", out);
}

std::string absolute_path(std::string_view rel_path, std::string_view base_dir)
{
    std::string out;
    (void)make_absolute_path(rel_path, base_dir, out);
    return out;
}

ErrorCode get_parent_path(std::string_view path, std::string& out)
{
    if (path.empty()) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }

    std::string_view operation = "Get parent path";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_result = fs_path.parent_path();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}, native path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED),
                           path.size(),
                           fs_result.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", operation, out);
    return ERR_COMM_SUCCESS;
}

std::string get_parent_path(std::string_view path)
{
    std::string out;
    (void)get_parent_path(path, out);
    return out;
}

ErrorCode get_filename(std::string_view path, std::string& out)
{
    if (path.empty()) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }

    std::string_view operation = "Get filename";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_result = fs_path.filename();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}, native path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED),
                           path.size(),
                           fs_result.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", operation, out);
    return ERR_COMM_SUCCESS;
}

std::string get_filename(std::string_view path)
{
    std::string out;
    (void)get_filename(path, out);
    return out;
}

ErrorCode get_stem(std::string_view path, std::string& out)
{
    if (path.empty()) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }

    std::string_view operation = "Get stem";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_result = fs_path.stem();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}, native path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED),
                           path.size(),
                           fs_result.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", operation, out);
    return ERR_COMM_SUCCESS;
}

std::string get_stem(std::string_view path)
{
    std::string out;
    (void)get_stem(path, out);
    return out;
}

ErrorCode get_extension(std::string_view path, std::string& out)
{
    if (path.empty()) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }

    std::string_view operation = "Get extension";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_result = fs_path.extension();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}, native path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED),
                           path.size(),
                           fs_result.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", operation, out);
    return ERR_COMM_SUCCESS;
}

std::string get_extension(std::string_view path)
{
    std::string out;
    (void)get_extension(path, out);
    return out;
}

ErrorCode is_absolute_path(std::string_view path, bool& out)
{
    std::string_view operation = "Check absolute path";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path size: {}.",
                           operation,
                           get_error_message(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    out = detail::is_platform_absolute(fs_path);
    return ERR_COMM_SUCCESS;
}

bool is_absolute_path(std::string_view path)
{
    bool out = false;
    (void)is_absolute_path(path, out);
    return out;
}

bool is_path_too_long(std::string_view path)
{
    return detail::is_path_too_long_utf8(path);
}

}  // namespace origin::filesystem
