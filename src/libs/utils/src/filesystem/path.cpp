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
#include "origin/common/format/kv.hpp"
#include "origin/common/types/error_code_types.h"

#include "origin/filesystem/filesystem.h"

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
                ORIGIN_DEBUG_ERROR("{} failed: part native path conversion failed. {}. {}, {}.",
                                   kOperation,
                                   format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                                   format_kv_field("idx", idx),
                                   format_kv_field("path", part));
                return ERR_FILESYS_PATH_UTF8_INVALID;
            }
            fs_parts.push_back(std::move(fs_part));
        }
        ++idx;
    }
    const fs::path combined = detail::join_paths(fs_parts);
    const std::string param = format_kv_field("parts", parts.size());
    std::string result;
    if (!detail::path_to_utf8(combined, result)) {
        ORIGIN_DEBUG_ERROR("{} failed: UTF-8 conversion failed. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_ENCODE_FAILED),
                           param,
                           format_kv_field("native_path_size", combined.native().size()));
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, format_kv_field("path", out));
    return ERR_COMM_SUCCESS;
}

// 纯词法路径操作的公共实现：统一处理空路径短路、UTF-8 转换、日志与错误码。
template <std::filesystem::path (*Op)(const std::filesystem::path&)>
ErrorCode path_lexical_impl(std::string_view operation, std::string_view path, std::string& out)
{
    if (path.empty()) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }
    const std::string param = format_kv_field("path", path);
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           operation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }
    const fs::path fs_result = Op(fs_path);
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERROR("{} failed: UTF-8 conversion failed. {}. {}, {}.",
                           operation,
                           format_error_code_name(ERR_FILESYS_PATH_ENCODE_FAILED),
                           param,
                           format_kv_field("native_path_size", fs_result.native().size()));
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", operation, format_kv_field("path", out));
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
        // 工作目录来自系统接口，没有对应的原始 UTF-8 文本，只能记录原生路径长度。
        ORIGIN_DEBUG_ERROR("{} failed: UTF-8 conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_ENCODE_FAILED),
                           format_kv_field("native_path_size", cwd.native().size()));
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
    const std::string param = format_kv_field("path", path);
    fs::path raw;
    if (!detail::utf8_to_path(path, raw)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    const fs::path p = detail::normalize_path(raw);
    std::string result;
    if (!detail::path_to_utf8(p, result)) {
        ORIGIN_DEBUG_ERROR("{} failed: UTF-8 conversion failed. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_ENCODE_FAILED),
                           param,
                           format_kv_field("native_path_size", p.native().size()));
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, format_kv_field("path", out));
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
    const std::string param = std::format(
        "{}, {}", format_kv_field("rel_path", rel_path), format_kv_field("base_dir", base_dir));
    fs::path fs_rel;
    fs::path fs_base;

    if (!detail::utf8_to_path(rel_path, fs_rel)) {
        ORIGIN_DEBUG_ERROR("{} failed: rel_path native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(base_dir, fs_base)) {
        ORIGIN_DEBUG_ERROR("{} failed: base_dir native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_result;

    const ErrorCode err_code = detail::make_absolute_path(fs_rel, fs_base, fs_result, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERROR("{} failed: UTF-8 conversion failed. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_ENCODE_FAILED),
                           param,
                           format_kv_field("native_path_size", fs_result.native().size()));
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, format_kv_field("path", out));
    return ERR_COMM_SUCCESS;
}

ErrorCode make_absolute_path(std::string_view path, std::string& out)
{
    if (path.empty()) {
        return get_current_working_directory(out);
    }
    constexpr std::string_view kOperation = "Make absolute path";
    const std::string param = format_kv_field("path", path);
    fs::path fs_path;

    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           param);
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    fs::path fs_absolute;
    const ErrorCode err_code = detail::make_absolute_path(fs_path, fs_absolute, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    std::string result;
    if (!detail::path_to_utf8(fs_absolute, result)) {
        ORIGIN_DEBUG_ERROR("{} failed: UTF-8 conversion failed. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_ENCODE_FAILED),
                           param,
                           format_kv_field("native_path_size", fs_absolute.native().size()));
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, format_kv_field("path", out));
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
    return path_lexical_impl<detail::get_parent_path>("Get parent path", path, out);
}

std::string get_parent_path(std::string_view path)
{
    std::string out;
    (void)get_parent_path(path, out);
    return out;
}

ErrorCode get_filename(std::string_view path, std::string& out)
{
    return path_lexical_impl<detail::get_filename>("Get filename", path, out);
}

std::string get_filename(std::string_view path)
{
    std::string out;
    (void)get_filename(path, out);
    return out;
}

ErrorCode get_stem(std::string_view path, std::string& out)
{
    return path_lexical_impl<detail::get_stem>("Get stem", path, out);
}

std::string get_stem(std::string_view path)
{
    std::string out;
    (void)get_stem(path, out);
    return out;
}

ErrorCode get_extension(std::string_view path, std::string& out)
{
    return path_lexical_impl<detail::get_extension>("Get extension", path, out);
}

std::string get_extension(std::string_view path)
{
    std::string out;
    (void)get_extension(path, out);
    return out;
}

ErrorCode is_absolute_path(std::string_view path, bool& out)
{
    constexpr std::string_view kOperation = "Check absolute path";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path", path));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    out = detail::is_absolute_path(fs_path);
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
    return detail::is_path_too_long(path);
}

}  // namespace origin::filesystem
