/**
 * @file path_impl.cpp
 * @brief 内部路径操作的实现。
 */
#include "filesystem/detail/path_impl.hpp"

#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"

#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/log_format.hpp"
#include "filesystem/detail/native/path_platform.hpp"

namespace fs = std::filesystem;

namespace origin::filesystem::detail {
ErrorCode get_current_working_directory(std::filesystem::path& out)
{
    constexpr std::string_view kOperation = "Get current working directory";
    std::error_code ec;
    const fs::path cwd = fs::current_path(ec);
    const ErrorCode err_code = to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: current_path failed. {}, {}.",
                           kOperation,
                           format_error_code_name(err_code),
                           format_system_error_fields(ec));
        return err_code;
    }
    out = cwd;
    return ERR_COMM_SUCCESS;
}

std::filesystem::path join_paths(const std::vector<std::filesystem::path>& parts)
{
    fs::path combined;
    for (const fs::path& part : parts) {
        if (!part.empty()) {
            combined /= part;
        }
    }
    return combined;
}

std::filesystem::path normalize_path(const std::filesystem::path& fs_path)
{
    return normalize_native(fs_path);
}

ErrorCode make_absolute_path(const std::filesystem::path& fs_rel,
                             const std::filesystem::path& fs_base,
                             std::filesystem::path& out,
                             std::string_view param)
{
    fs::path fs_combined;

    if (fs_rel.empty()) {
        fs_combined = fs_base;
    } else if (is_platform_absolute(fs_rel) || fs_rel.has_root_name() ||
               fs_rel.has_root_directory()) {
        fs_combined = fs_rel;
    } else {
        fs_combined = fs_base / fs_rel;
    }
    const std::string context = param.empty() ? std::format("{}, {}",
                                                            format_path_field("rel_path", fs_rel),
                                                            format_path_field("base_dir", fs_base))
                                              : std::string(param);

    return make_absolute_path(fs_combined, out, context);
}

ErrorCode make_absolute_path(const std::filesystem::path& fs_path,
                             std::filesystem::path& out,
                             std::string_view param)
{
    if (fs_path.empty()) {
        return get_current_working_directory(out);
    }
    constexpr std::string_view kOperation = "Make absolute path";
    const std::string context =
        param.empty() ? format_path_field("path", fs_path) : std::string(param);

    fs::path fs_absolute;
    const ErrorCode err_code = absolute_native(fs_path, fs_absolute);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: absolute_native failed. {}. {}.",
                           kOperation,
                           format_error_code_name(err_code),
                           context);
        return err_code;
    }
    out = fs_absolute;
    return ERR_COMM_SUCCESS;
}

std::filesystem::path get_parent_path(const std::filesystem::path& fs_path)
{
    return fs_path.parent_path();
}

std::filesystem::path get_filename(const std::filesystem::path& fs_path)
{
    return fs_path.filename();
}

std::filesystem::path get_stem(const std::filesystem::path& fs_path)
{
    return fs_path.stem();
}

std::filesystem::path get_extension(const std::filesystem::path& fs_path)
{
    return fs_path.extension();
}

bool is_absolute_path(const std::filesystem::path& fs_path)
{
    return is_platform_absolute(fs_path);
}

bool is_path_too_long(std::string_view path)
{
    return is_path_too_long_utf8(path);
}

}  // namespace origin::filesystem::detail
