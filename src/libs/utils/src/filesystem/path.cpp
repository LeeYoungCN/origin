/**
 * @file path.cpp
 * @brief 路径操作实现。
 */
#include <cstddef>
#include <filesystem>
#include <format>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/log_format.hpp"
#include "filesystem/detail/native/path_platform.hpp"
#include "filesystem/detail/path_encoding.hpp"
#include "filesystem/detail/path_impl.hpp"

namespace origin::filesystem {
namespace fs = std::filesystem;

namespace {

// join_paths 的公共实现：Parts 为 std::vector<std::string> 或
// std::initializer_list<std::string_view>，统一按 string_view 逐段处理。
template <typename Parts>
ErrorCode join_paths_impl(const Parts& parts, std::string& out)
{
    if (parts.size() == 0) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }
    constexpr std::string_view kOperation = "Join paths";
    std::vector<fs::path> fs_parts;
    fs_parts.reserve(parts.size());
    size_t idx = 0;
    for (const auto& element : parts) {
        const std::string_view part = element;
        if (!part.empty()) {
            fs::path fs_part;
            if (!detail::utf8_to_path(part, fs_part)) {
                ORIGIN_DEBUG_ERROR("{} failed. {}. idx={}, size={}.",
                                   kOperation,
                                   format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                                   idx,
                                   part.size());
                return ERR_FILESYS_PATH_UTF8_INVALID;
            }
            fs_parts.push_back(std::move(fs_part));
        }
        ++idx;
    }
    const fs::path combined = detail::join_paths(fs_parts);
    std::string result;
    if (!detail::path_to_utf8(combined, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. parts={}, native_path_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_ENCODE_FAILED),
                           parts.size(),
                           combined.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, detail::format_log_field("path", out));
    return ERR_COMM_SUCCESS;
}

}  // namespace

// ------------------------------ 系统路径接口 ------------------------------

ErrorCode get_current_working_directory(std::string& out)
{
    constexpr std::string_view kOperation = "Get current working directory";
    fs::path cwd;
    const ErrorCode err_code = detail::get_current_working_directory(cwd);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    std::string result;
    if (!detail::path_to_utf8(cwd, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. native_path_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_ENCODE_FAILED),
                           cwd.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    return ERR_COMM_SUCCESS;
}

std::string get_current_working_directory()
{
    std::string out;
    (void)get_current_working_directory(out);
    return out;
}

// ------------------------------ 路径处理接口 ------------------------------
ErrorCode join_paths(const std::vector<std::string>& parts, std::string& out)
{
    return join_paths_impl(parts, out);
}

ErrorCode join_paths(std::initializer_list<std::string_view> parts, std::string& out)
{
    return join_paths_impl(parts, out);
}

std::string join_paths(const std::vector<std::string>& parts)
{
    std::string out;
    (void)join_paths(parts, out);
    return out;
}

std::string join_paths(std::initializer_list<std::string_view> parts)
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
    constexpr std::string_view kOperation = "Normalize path";
    fs::path raw;
    if (!detail::utf8_to_path(path, raw)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    const fs::path p = detail::normalize_path(raw);
    std::string result;
    if (!detail::path_to_utf8(p, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path_size={}, native_path_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_ENCODE_FAILED),
                           path.size(),
                           p.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, detail::format_log_field("path", out));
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
        return get_current_working_directory(out);
    }
    constexpr std::string_view kOperation = "Make absolute path";
    fs::path fs_rel;
    fs::path fs_base;

    if (!detail::utf8_to_path(rel_path, fs_rel)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. rel_path_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           rel_path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(base_dir, fs_base)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. base_dir_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           base_dir.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_result;
    const std::string param = std::format("{}, {}",
                                          detail::format_log_field("rel_path", rel_path),
                                          detail::format_log_field("base_dir", base_dir));
    const ErrorCode err_code = detail::make_absolute_path(fs_rel, fs_base, fs_result, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}, native_path_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_ENCODE_FAILED),
                           param,
                           fs_result.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, detail::format_log_field("path", out));
    return ERR_COMM_SUCCESS;
}

ErrorCode make_absolute_path(std::string_view path, std::string& out)
{
    if (path.empty()) {
        return get_current_working_directory(out);
    }
    constexpr std::string_view kOperation = "Make absolute path";
    fs::path fs_path;

    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. path_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           path.size());
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_absolute;
    const std::string param = detail::format_log_field("path", path);
    const ErrorCode err_code = detail::make_absolute_path(fs_path, fs_absolute, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    std::string result;
    if (!detail::path_to_utf8(fs_absolute, result)) {
        ORIGIN_DEBUG_ERROR("{} failed. {}. {}, native_path_size={}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_PATH_ENCODE_FAILED),
                           param,
                           fs_absolute.native().size());
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, detail::format_log_field("path", out));
    return ERR_COMM_SUCCESS;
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
