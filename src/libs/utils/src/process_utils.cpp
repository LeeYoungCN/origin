/**
 * @file process_utils.cpp
 * @brief 进程信息查询实现。
 */
#include "origin/process/process.h"

#include "detail/utf8.hpp"
#include "filesystem/detail/error_code_conversion.hpp"

#if OS_WINDOWS

// SDK 窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <errhandlingapi.h>
#include <libloaderapi.h>
#include <minwindef.h>
#include <processthreadsapi.h>
#include <stringapiset.h>
#include <winnls.h>

#include "origin/utils/utils_error_code.h"

#elif OS_LINUX
#include <unistd.h>  // Linux的readlink函数
#elif OS_MACOS
#include <mach-o/dyld.h>  // macOS的_NSGetExecutablePath
#include <unistd.h>

#include <cstdint>
#endif
#include <string>
#include <string_view>
#include <system_error>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/macros/compiler.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/process_types.h"

#include "origin/filesystem/filesystem.h"

namespace origin::process {
using namespace origin::filesystem;

ErrorCode get_proc_path(std::string& out)
{
#if OS_WINDOWS
    // 常见路径在 MAX_PATH_STD 内，先按标准长度查询；不够时一次性扩到长路径上限，
    // 避免按 260 → 520 → 1040… 多次翻倍调用。
    std::wstring widePath(MAX_PATH_STD, L'\0');
    DWORD length =
        GetModuleFileNameW(nullptr, widePath.data(), static_cast<DWORD>(widePath.size()));
    if (length == 0) {
        const DWORD error = GetLastError();
        ORIGIN_DEBUG_ERR("[WIN32] Get process path failed, error: {}", error);
        const ErrorCode ec = origin::filesystem::detail::to_error_code(
            std::error_code(static_cast<int>(error), std::system_category()));
        return ec == ERR_COMM_SUCCESS ? ERR_COMM_SYSTEM_ERROR : ec;
    }
    if (length >= widePath.size()) {
        // MAX_PATH_LONG 是路径字符数上限，缓冲区再多留一个 NUL 的位置。
        widePath.resize(MAX_PATH_LONG + 1);
        length =
            GetModuleFileNameW(nullptr, widePath.data(), static_cast<DWORD>(widePath.size()));
        if (length == 0) {
            const DWORD error = GetLastError();
            ORIGIN_DEBUG_ERR("[WIN32] Get process path failed, error: {}", error);
            const ErrorCode ec = origin::filesystem::detail::to_error_code(
                std::error_code(static_cast<int>(error), std::system_category()));
            return ec == ERR_COMM_SUCCESS ? ERR_COMM_SYSTEM_ERROR : ec;
        }
        if (length >= widePath.size()) {
            ORIGIN_DEBUG_ERR("[WIN32] Get process path is too long.");
            return ERR_UTILS_PATH_TOO_LONG;
        }
    }

    if (!origin::utf8::wide_to_utf8(std::wstring_view(widePath.data(), length), out)) {
        ORIGIN_DEBUG_ERR("[WIN32] Get process path failed. invalid path.");
        return ERR_UTILS_PATH_INVALID;
    }
#elif OS_LINUX
    char path[MAX_PATH_STD] = {'\0'};
    auto length = readlink("/proc/self/exe", path, MAX_PATH_STD - 1);
    if (length == -1) {
        ORIGIN_DEBUG_ERR("[Linux] Get process path failed.");
        return ERR_COMM_SYSTEM_ERROR;
    }
    path[length] = '\0';
    out = path;
    ORIGIN_DEBUG_TRACE("Get process path: {}", path);
#elif OS_MACOS
    char path[MAX_PATH_STD] = {'\0'};
    uint32_t size = sizeof(path);
    if (_NSGetExecutablePath(path, &size) != 0) {
        ORIGIN_DEBUG_ERR("[Macos] Get process path failed.");
        return ERR_COMM_SYSTEM_ERROR;
    }
    out = path;
    ORIGIN_DEBUG_TRACE("Get process path: {}", path);
#else
#error "Unsupport system."
#endif
    return ERR_COMM_SUCCESS;
}

std::string get_proc_path()
{
    std::string out;
    (void)get_proc_path(out);
    return out;
}

ErrorCode get_proc_directory(std::string& out)
{
    std::string path;
    const ErrorCode rc = get_proc_path(path);
    if (rc != ERR_COMM_SUCCESS) {
        return rc;
    }
    out = get_directory(path);
    return ERR_COMM_SUCCESS;
}

ErrorCode get_proc_filename_stem(std::string& out)
{
    std::string path;
    const ErrorCode rc = get_proc_path(path);
    if (rc != ERR_COMM_SUCCESS) {
        return rc;
    }
    out = get_filename_stem(path);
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

std::string get_proc_directory()
{
    std::string out;
    (void)get_proc_directory(out);
    return out;
}

std::string get_proc_filename_stem()
{
    std::string out;
    (void)get_proc_filename_stem(out);
    return out;
}

}  // namespace origin::process
