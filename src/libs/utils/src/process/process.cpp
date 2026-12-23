/**
 * @file process.cpp
 * @brief 进程信息查询实现。
 */
#include "origin/process/process.h"

#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// SDK 窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <errhandlingapi.h>
#include <libloaderapi.h>
#include <minwindef.h>
#include <processthreadsapi.h>

#include <string_view>
#include <system_error>

#include "detail/utf8.hpp"
#include "filesystem/detail/error_code_conversion.hpp"

#elif OS_LINUX
#include <unistd.h>  // Linux的readlink函数
#elif OS_MACOS
#include <mach-o/dyld.h>  // macOS的_NSGetExecutablePath
#include <unistd.h>

#include <cstdint>
#endif
#include <string>

#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/process_types.h"

#include "origin/filesystem/filesystem.h"

namespace origin::process {
using namespace origin::filesystem;

ErrorCode get_executable_path(std::string& out)
{
#if OS_WINDOWS
    // 常见路径在 kMaxPathStd 内，先按标准长度查询；不够时一次性扩到长路径上限，
    // 避免按 260 → 520 → 1040… 多次翻倍调用。
    std::wstring wide_path(kMaxPathStd, L'\0');
    DWORD length =
        GetModuleFileNameW(nullptr, wide_path.data(), static_cast<DWORD>(wide_path.size()));
    if (length == 0) {
        const DWORD error = GetLastError();
        ORIGIN_DEBUG_ERROR("[WIN32] Get executable path failed, error: {}", error);
        const ErrorCode ec = origin::filesystem::detail::to_error_code(
            std::error_code(static_cast<int>(error), std::system_category()));
        return ec == ERR_COMM_SUCCESS ? ERR_COMM_SYSTEM_ERROR : ec;
    }
    if (length >= wide_path.size()) {
        // kMaxPathLong 是路径字符数上限，缓冲区再多留一个 NUL 的位置。
        wide_path.resize(kMaxPathLong + 1);
        length =
            GetModuleFileNameW(nullptr, wide_path.data(), static_cast<DWORD>(wide_path.size()));
        if (length == 0) {
            const DWORD error = GetLastError();
            ORIGIN_DEBUG_ERROR("[WIN32] Get executable path failed, error: {}", error);
            const ErrorCode ec = origin::filesystem::detail::to_error_code(
                std::error_code(static_cast<int>(error), std::system_category()));
            return ec == ERR_COMM_SUCCESS ? ERR_COMM_SYSTEM_ERROR : ec;
        }
        if (length >= wide_path.size()) {
            ORIGIN_DEBUG_ERROR("[WIN32] Get executable path is too long.");
            return ERR_FILESYS_PATH_TOO_LONG;
        }
    }

    if (!origin::utf8::wide_to_utf8(std::wstring_view(wide_path.data(), length), out)) {
        ORIGIN_DEBUG_ERROR("[WIN32] Get executable path failed. {}.",
                           get_error_message(ERR_FILESYS_PATH_ENCODE_FAILED));
        return ERR_FILESYS_PATH_ENCODE_FAILED;
    }
#elif OS_LINUX
    char path[kMaxPathStd] = {'\0'};
    auto length = readlink("/proc/self/exe", path, kMaxPathStd - 1);
    if (length == -1) {
        ORIGIN_DEBUG_ERROR("[Linux] Get executable path failed.");
        return ERR_COMM_SYSTEM_ERROR;
    }
    path[length] = '\0';
    out = path;
    ORIGIN_DEBUG_TRACE("Get executable path: {}", path);
#elif OS_MACOS
    char path[kMaxPathStd] = {'\0'};
    uint32_t size = sizeof(path);
    if (_NSGetExecutablePath(path, &size) != 0) {
        ORIGIN_DEBUG_ERROR("[Macos] Get executable path failed.");
        return ERR_COMM_SYSTEM_ERROR;
    }
    out = path;
    ORIGIN_DEBUG_TRACE("Get executable path: {}", path);
#else
#error "Unsupport system."
#endif
    return ERR_COMM_SUCCESS;
}

std::string get_executable_path()
{
    std::string out;
    (void)get_executable_path(out);
    return out;
}

ErrorCode get_executable_directory(std::string& out)
{
    std::string path;
    const ErrorCode rc = get_executable_path(path);
    if (rc != ERR_COMM_SUCCESS) {
        return rc;
    }
    out = get_parent_path(path);
    return ERR_COMM_SUCCESS;
}

ProcessId get_curr_proc_id()
{
    ProcessId pid = 0;
#if OS_WINDOWS
    pid = GetCurrentProcessId();
#else
    pid = getpid();
#endif
    return pid;
}
// ------------------------------ 值返回便捷重载 ------------------------------

std::string get_executable_directory()
{
    std::string out;
    (void)get_executable_directory(out);
    return out;
}

}  // namespace origin::process
