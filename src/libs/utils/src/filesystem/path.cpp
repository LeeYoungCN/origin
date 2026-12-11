/**
 * @file path.cpp
 * @brief 路径操作实现。
 */

#include <cstddef>
#include <exception>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/macros/compiler.h"

#include "filesystem/detail/path_encoding.hpp"

#if OS_WINDOWS
// SDK 的窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <stringapiset.h>
#include <winnls.h>
#endif

#include "origin/common/types/error_code_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "filesystem/detail/error_code_conversion.hpp"

namespace origin::filesystem {
namespace fs = std::filesystem;

// ------------------------------ 系统路径接口 ------------------------------

ErrorCode get_current_working_dir(std::string& out)
{
    std::error_code ec;
    const fs::path cwd = fs::current_path(ec);

    if (ErrorCode err = detail::to_error_code(ec); err != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("Get current working directory failed. {}.", get_utils_err_msg(err));
        return err;
    }
    std::string result;
    if (!detail::path_to_utf8(cwd, result)) {
        ORIGIN_DEBUG_ERR("Get current working directory failed. {}.",
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED));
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

    fs::path combine;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (parts[i].empty()) {
            continue;
        }
        fs::path tmp;
        if (!detail::utf8_to_path(parts[i], tmp)) {
            ORIGIN_DEBUG_ERR("Join paths failed. {}. idx: {}, size: {}.",
                             get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                             i,
                             parts[i].size());
            return ERR_UTILS_PATH_UTF8_INVALID;
        }
        combine /= tmp;
    }
    std::string result;
    if (!detail::path_to_utf8(combine, result)) {
        ORIGIN_DEBUG_ERR("Join paths failed. {}.", get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED));
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("Join paths success. path: \"{}\".", out);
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

    fs::path raw;
    if (!detail::utf8_to_path(path, raw)) {
        ORIGIN_DEBUG_ERR("Normalize path failed. {}. size: {}.",
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    fs::path p = raw.lexically_normal();
    std::string result;
    if (!detail::path_to_utf8(p, result)) {
        ORIGIN_DEBUG_ERR("Normalize path failed. {}.",
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED));
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("Normalize path success. path: \"{}\".", out);
    return ERR_COMM_SUCCESS;
}

std::string normalize_path(std::string_view path)
{
    std::string out;
    (void)normalize_path(path, out);
    return out;
}

ErrorCode make_absolute_path(std::string_view relPath, std::string_view baseDir, std::string& out)
{
    if (relPath.empty() && baseDir.empty()) {
        return get_current_working_dir(out);
    }

    fs::path fs_rel;
    fs::path fs_base;

    if (!detail::utf8_to_path(relPath, fs_rel)) {
        ORIGIN_DEBUG_ERR("Make absolute path failed. {}. relPath size: {}.",
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         relPath.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    if (!detail::utf8_to_path(baseDir, fs_base)) {
        ORIGIN_DEBUG_ERR("Make absolute path failed. {}. baseDir size: {}.",
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         baseDir.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

#if OS_WINDOWS
    // UNC 路径按系统语义原样返回：MSVC 与 MinGW 对它的解析不一致，
    // 且 \\?\ 前缀经过 lexically_normal 可能被改写。
    const auto is_unc_path = [](std::string_view path) {
        return path.size() >= 3 && path[0] == path[1] && (path[0] == '\\' || path[0] == '/');
    };

    if (is_unc_path(relPath)) {
        out.assign(relPath);
        ORIGIN_DEBUG_TRACE("Make absolute path success. path: \"{}\".", out);
        return ERR_COMM_SUCCESS;
    }
#endif

    std::error_code ec;
    fs::path fs_result;

    if (relPath.empty()) {
        fs_result = fs::absolute(fs_base, ec);
    } else if (fs_rel.is_absolute()) {
        fs_result = fs_rel;
    } else if (fs_rel.has_root_name() || fs_rel.has_root_directory()) {
        fs_result = fs::absolute(fs_rel, ec);
    } else {
        fs_result = fs::absolute(fs_base / fs_rel, ec);
    }

    ErrorCode errCode = detail::to_error_code(ec);
    if (errCode != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("Make absolute path failed. {}. relPath size: {}, baseDir size: {}.",
                         get_utils_err_msg(errCode),
                         relPath.size(),
                         baseDir.size());
        return errCode;
    }

    std::string result;
    if (!detail::path_to_utf8(fs_result.lexically_normal(), result)) {
        ORIGIN_DEBUG_ERR("To absolute path failed. {}.",
                         get_utils_err_msg(ERR_UTILS_PATH_ENCODE_FAILED));
        return ERR_UTILS_PATH_ENCODE_FAILED;
    }
    out = std::move(result);
    ORIGIN_DEBUG_TRACE("Make absolute path success. path: \"{}\".", out);
    return ERR_COMM_SUCCESS;
}

ErrorCode make_absolute_path(std::string_view relPath, std::string& out)
{
    return make_absolute_path(relPath, "", out);
}

std::string get_directory(std::string_view path)
{
    try {
        fs::path const proc(path);
        return proc.parent_path().string();
    } catch (...) {
        return {};
    }
}

std::string get_filename(std::string_view path)
{
    try {
        fs::path const p(path);
        return p.filename().string();
    } catch (...) {
        return {};
    }
}

std::string get_filename_stem(std::string_view path)
{
    try {
        fs::path const p(path);
        return p.stem().string();
    } catch (...) {
        return {};
    }
}

std::string get_extension(std::string_view path)
{
    try {
        fs::path const p(path);
        return p.extension().string();
    } catch (...) {
        return {};
    }
}

bool is_absolute_path(std::string_view path)
{
    try {
        return fs::path(path).is_absolute();
    } catch (...) {
        return false;
    }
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
