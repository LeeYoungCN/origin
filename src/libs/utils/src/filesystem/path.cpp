/**
 * @file path.cpp
 * @brief 路径操作实现。
 */
#include "origin/common/macros/compiler.h"
#if OS_WINDOWS
// SDK 的窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <stringapiset.h>
#include <winnls.h>
#endif

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/error_code_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem {
namespace fs = std::filesystem;

namespace {
#if OS_WINDOWS
// 判断是否以两个连续且相同的分隔符开头，例如 "\\server\share"、
// "//server/share"、"\\?\C:\dir"、"\\.\COM1"。这里只做字符串分流，
// 不表示一定是 UNC 或绝对路径，也会命中 "///"、"//server" 等不完整形式。
bool is_windows_double_separator_path(std::string_view path)
{
    // 长度至少 3，排除只有两个分隔符的 "\\" 和 "//"；
    // path[0] == path[1] 排除 "\//"、"/\\" 这种混用。
    return path.size() >= 3 && path[0] == path[1] && (path[0] == '\\' || path[0] == '/');
}

// 判断双分隔符开头的路径是否构成 Windows 绝对路径。
// 返回 true 的路径：
// - UNC：\\server\share、\\server\share\dir、//server/share/dir；
// - 扩展长度路径：\\?\C:\dir、\\?\UNC\server\share；
// - 设备路径：\\.\COM1、\\.\PhysicalDrive0。
// 返回 false 的路径：
// - 不完整 UNC：\\server、\\server\；
// - server/share 为空：\\\share、\\server\\dir；
// - 仅重复分隔符：///；
// - 单独的 \\?\ 或 \\.\。
bool is_windows_absolute_path(std::string_view path)
{
    if (path.size() < 5) {
        // 长度不足以同时容纳 "\\"、非空 server、分隔符、非空 share，
        // 也无法容纳带内容的 "\\?\" / "\\.\" 前缀；例如 "\\a"、"\\?\"、"//a"。
        return false;
    }

    const char sep = path[0];
    if ((sep != '\\' && sep != '/') || path[1] != sep) {
        // 不是双分隔符开头，例如 "C:\foo"、"\foo"、"/foo"、"\\/server"。
        return false;
    }

    if ((path[2] == '?' || path[2] == '.') && (path[3] == '\\' || path[3] == '/')) {
        // 扩展长度路径或设备路径：\\?\C:\dir、\\?\UNC\server\share、\\.\COM1。
        return true;
    }

    const size_t serverEnd = path.find_first_of("\\/", 2);
    if (serverEnd == std::string_view::npos || serverEnd == 2) {
        // 找不到 server 结束分隔符，或 server 为空：
        // \\server（不完整）、\\\share、//server。
        return false;
    }

    const size_t shareBegin = serverEnd + 1;
    if (shareBegin >= path.size()) {
        // 只有 server 和结尾分隔符，没有 share：\\server\、//server/。
        return false;
    }

    const size_t shareEnd = path.find_first_of("\\/", shareBegin);
    if (shareEnd == shareBegin) {
        // share 为空：\\server\\dir、//server//dir。
        return false;
    }

    // server 和 share 都非空：\\server\share、//server/share/dir。
    return true;
}
#endif
}  // namespace

// ------------------------------ 系统路径接口 ------------------------------

ErrorCode get_current_working_dir(std::string& out)
{
    std::error_code ec;
    const fs::path cwd = fs::current_path(ec);
    std::string_view action = "Get current working directory";
    if (ErrorCode err = detail::to_error_code(ec); err != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("{} failed. {}.", action, get_utils_err_msg(err));
        return err;
    }
    std::string result;
    if (!detail::path_to_utf8(cwd, result)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. native path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED),
                         cwd.native().size());
        return ERR_UTILS_PATH_ENCODE_FAILED;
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
    std::string_view action = "Join paths";
    fs::path combine;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (parts[i].empty()) {
            continue;
        }
        fs::path tmp;
        if (!detail::utf8_to_path(parts[i], tmp)) {
            ORIGIN_DEBUG_ERR("{} failed. {}. idx: {}, size: {}.",
                             action,
                             get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                             i,
                             parts[i].size());
            return ERR_UTILS_PATH_UTF8_INVALID;
        }
        combine /= tmp;
    }
    std::string result;
    if (!detail::path_to_utf8(combine, result)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. parts: {}, native path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED),
                         parts.size(),
                         combine.native().size());
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", action, out);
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
    std::string_view action = "Normalize path";
    fs::path raw;
    if (!detail::utf8_to_path(path, raw)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    fs::path p = raw.lexically_normal();
    std::string result;
    if (!detail::path_to_utf8(p, result)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}, native path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED),
                         path.size(),
                         p.native().size());
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", action, out);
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
    std::string_view action = "Make absolute path";
    fs::path fs_rel;
    fs::path fs_base;

    if (!detail::utf8_to_path(rel_path, fs_rel)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. rel_path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         rel_path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(base_dir, fs_base)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. base_dir size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         base_dir.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

#if OS_WINDOWS
    if (is_windows_double_separator_path(rel_path)) {
        out.assign(rel_path);
        ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", action, out);
        return ERR_COMM_SUCCESS;
    }
#endif

    std::error_code ec;
    fs::path fs_combined;

    if (rel_path.empty()) {
        fs_combined = fs::absolute(fs_base, ec);
    } else if (fs_rel.is_absolute()) {
        fs_combined = fs_rel;
    } else if (fs_rel.has_root_name() || fs_rel.has_root_directory()) {
        fs_combined = fs::absolute(fs_rel, ec);
    } else {
        fs_combined = fs::absolute(fs_base / fs_rel, ec);
    }

    ErrorCode err_code = detail::to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("{} failed. {}. rel_path size: {}, base_dir size: {}.",
                         action,
                         get_utils_err_msg(err_code),
                         rel_path.size(),
                         base_dir.size());
        return err_code;
    }
    const auto fs_result = fs_combined.lexically_normal();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERR(
            "{} failed. {}. rel_path size: {}, base_dir size: {}, native path size: {}.",
            action,
            get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED),
            rel_path.size(),
            base_dir.size(),
            fs_result.native().size());
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", action, out);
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

    std::string_view action = "Get parent path";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    fs::path fs_result = fs_path.parent_path();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}, native path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED),
                         path.size(),
                         fs_result.native().size());
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", action, out);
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

    std::string_view action = "Get filename";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    fs::path fs_result = fs_path.filename();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}, native path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED),
                         path.size(),
                         fs_result.native().size());
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", action, out);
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

    std::string_view action = "Get stem";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    fs::path fs_result = fs_path.stem();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}, native path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED),
                         path.size(),
                         fs_result.native().size());
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", action, out);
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

    std::string_view action = "Get extension";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    fs::path fs_result = fs_path.extension();
    std::string result;
    if (!detail::path_to_utf8(fs_result, result)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}, native path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED),
                         path.size(),
                         fs_result.native().size());
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("{} success. path: \"{}\".", action, out);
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
    std::string_view action = "Check absolute path";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         action,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }
#if OS_WINDOWS
    if (is_windows_double_separator_path(path)) {
        out = is_windows_absolute_path(path);
        return ERR_COMM_SUCCESS;
    }
#endif
    out = fs_path.is_absolute();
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
#if OS_WINDOWS
    // Windows 路径长度按 UTF-16 码元计算，不能直接用 UTF-8 字节数。
    const int wideLength = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, path.data(), static_cast<int>(path.size()), nullptr, 0);
    if (wideLength <= 0) {
        // 无法转换的路径不可能被 Windows API 使用，按“过长”处理。
        return true;
    }
    return static_cast<size_t>(wideLength) > MAX_PATH_LONG;
#else
    return path.length() > MAX_PATH_STD;
#endif
}

}  // namespace origin::filesystem
