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
            ORIGIN_DEBUG_ERR("Join paths failed. {}. idx: {}, path: \"{}\".",
                             get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID), i,
                             parts[i]);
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
    return ERR_COMM_SUCCESS;
}

ErrorCode normalize_path(std::string_view path, std::string& out)
{
    try {
        out = fs::path(path).lexically_normal().string();
        return ERR_COMM_SUCCESS;
    } catch (const fs::filesystem_error& e) {
        const ErrorCode code = detail::to_error_code(e.code());
        ORIGIN_DEBUG_ERR("Normalize path failed. path: \"{}\", message: {}. ex: {}",
                         path,
                         get_utils_err_msg(code),
                         e.what());
        return code;
    } catch (const std::exception& e) {
        const ErrorCode code = detail::to_error_code(e);
        ORIGIN_DEBUG_ERR("Normalize path failed. path: \"{}\", message: {}. ex: {}",
                         path,
                         get_utils_err_msg(code),
                         e.what());
        return code;
    }
}

ErrorCode to_absolute_path(std::string_view relPath, std::string_view baseDir, std::string& out)
{
    if (relPath.empty()) {
        out.clear();
        return ERR_COMM_SUCCESS;
    }

    try {
        std::string base;
        if (baseDir.empty()) {
            const ErrorCode rc = get_current_working_dir(base);
            if (rc != ERR_COMM_SUCCESS) {
                return rc;
            }
        } else {
            base.assign(baseDir);
        }

        fs::path const combined = fs::path(base) / fs::path(relPath);
        out = fs::absolute(combined).lexically_normal().string();
        return ERR_COMM_SUCCESS;
    } catch (const fs::filesystem_error& e) {
        const ErrorCode code = detail::to_error_code(e.code());
        ORIGIN_DEBUG_ERR("Absolute path failed. path: \"{}\", message: {}. ex: {}",
                         relPath,
                         get_utils_err_msg(code),
                         e.what());
        return code;
    } catch (const std::exception& e) {
        const ErrorCode code = detail::to_error_code(e);
        ORIGIN_DEBUG_ERR("Absolute path failed. path: \"{}\", message: {}. ex: {}",
                         relPath,
                         get_utils_err_msg(code),
                         e.what());
        return code;
    }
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

// ------------------------------ 值返回便捷重载 ------------------------------
std::string get_current_working_dir()
{
    std::string out;
    (void)get_current_working_dir(out);
    return out;
}

std::string join_paths(const std::vector<std::string>& parts)
{
    std::string out;
    (void)join_paths(parts, out);
    return out;
}

std::string normalize_path(std::string_view path)
{
    std::string out;
    (void)normalize_path(path, out);
    return out;
}

std::string to_absolute_path(std::string_view relPath, std::string_view baseDir)
{
    std::string out;
    (void)to_absolute_path(relPath, baseDir, out);
    return out;
}

}  // namespace origin::filesystem
