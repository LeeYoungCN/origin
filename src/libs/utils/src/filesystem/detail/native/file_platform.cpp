/**
 * @file file_platform.cpp
 * @brief 文件元数据接口平台差异封装的实现。
 */
#include "filesystem/detail/native/file_platform.hpp"

#include "origin/common/error/error_codes.h"
#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// SDK 的窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <errhandlingapi.h>
#include <fileapi.h>
#include <minwinbase.h>
#include <minwindef.h>
#include <winnt.h>

#include <cstdint>
#else
#include <chrono>
#endif  // OS_WINDOWS

#include <filesystem>
#include <system_error>

#if OS_WINDOWS
#include "origin/common/constants/date_time_constants.h"
#endif  // OS_WINDOWS
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"

#include "filesystem/detail/error_code_conversion.hpp"

namespace origin::filesystem::detail {
namespace fs = std::filesystem;

ErrorCode get_file_modify_time_native(const std::filesystem::path& fs_path, TimestampMs& out)
{
#if OS_WINDOWS
    WIN32_FILE_ATTRIBUTE_DATA file_attr{};
    if (::GetFileAttributesExW(fs_path.native().c_str(), GetFileExInfoStandard, &file_attr) == 0) {
        const std::error_code ec(static_cast<int>(::GetLastError()), std::system_category());
        return to_error_code(ec);
    }

    // FILETIME 基准为 1601-01-01，单位 100ns；转毫秒后减去 1601 到 1970 的毫秒差。
    ULARGE_INTEGER file_time{};
    file_time.LowPart = file_attr.ftLastWriteTime.dwLowDateTime;
    file_time.HighPart = file_attr.ftLastWriteTime.dwHighDateTime;
    const std::int64_t total_ms = static_cast<std::int64_t>(file_time.QuadPart) /
                                  origin::date_time::kHundredNanosecondsPerMillisecond;
    out = total_ms - origin::date_time::kWindowsEpochToUnixEpochMs;
    return ERR_COMM_SUCCESS;
#else
    std::error_code ec;
    const fs::file_time_type file_time = fs::last_write_time(fs_path, ec);
    if (ec) {
        return to_error_code(ec);
    }
    const auto sys_time = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        file_time - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
    const auto ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(sys_time.time_since_epoch());
    out = static_cast<TimestampMs>(ms.count());
    return ERR_COMM_SUCCESS;
#endif
}

}  // namespace origin::filesystem::detail
