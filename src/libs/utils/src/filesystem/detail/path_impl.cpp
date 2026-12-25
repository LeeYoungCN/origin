/**
 * @file path_impl.cpp
 * @brief 内部路径操作的实现。
 */
#include "filesystem/detail/path_impl.hpp"

#include <filesystem>
#include <string_view>
#include <system_error>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"

#include "filesystem/detail/error_code_conversion.hpp"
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
        ORIGIN_DEBUG_ERROR("{} failed. {}.", kOperation, format_error_code(err_code));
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
}  // namespace origin::filesystem::detail
