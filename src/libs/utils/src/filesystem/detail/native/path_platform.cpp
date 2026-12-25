/**
 * @file path_platform.cpp
 * @brief 路径接口平台差异封装的实现。
 */
#include "filesystem/detail/native/path_platform.hpp"

#include "origin/common/error/error_codes.h"
#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// SDK 的窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <errhandlingapi.h>
#include <fileapi.h>
#include <minwindef.h>
#include <stringapiset.h>
#include <winnls.h>

#include <cstddef>
#include <string>
#include <utility>
#endif  // OS_WINDOWS

#include <filesystem>
#include <string_view>
#include <system_error>

#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/types/error_code_types.h"

#include "filesystem/detail/error_code_conversion.hpp"

namespace origin::filesystem::detail {
namespace fs = std::filesystem;

namespace {
#if OS_WINDOWS
// 用 GetFullPathNameW 做绝对化：MSVC 的 std::filesystem::absolute 也走这个 API，
// MinGW/libstdc++ 的实现则会给 UNC 路径拼上 cwd，这里统一按 Win32 规则。
ErrorCode windows_get_full_path(const fs::path& path, fs::path& out)
{
    const std::wstring& native = path.native();
    DWORD size = ::GetFullPathNameW(native.c_str(), 0, nullptr, nullptr);
    if (size == 0) {
        const std::error_code ec(static_cast<int>(::GetLastError()), std::system_category());
        return to_error_code(ec);
    }

    for (;;) {
        std::wstring buffer(size, L'\0');
        const DWORD written = ::GetFullPathNameW(native.c_str(), size, buffer.data(), nullptr);
        if (written == 0) {
            const std::error_code ec(static_cast<int>(::GetLastError()), std::system_category());
            return to_error_code(ec);
        }
        if (written < size) {
            buffer.resize(written);
            out = fs::path(std::move(buffer));
            return ERR_COMM_SUCCESS;
        }
        // 缓冲区仍不够时 written 是需要的大小（含结尾 NUL），按它重试。
        size = written;
    }
}

// MinGW 的 lexically_normal 会把 UNC 根 \\server\share 折成 \server\share，
// 这里先摘出根、只规范化剩余部分再拼回，保证与 MSVC 行为一致。
std::wstring normalize_windows_native(const std::wstring& native)
{
    const std::wstring_view view(native);
    if (view.size() < 2 || view[0] != view[1] || (view[0] != '\\' && view[0] != '/')) {
        return fs::path(native).lexically_normal().native();
    }

    const size_t server_end = view.find_first_of(L"\\/", 2);
    if (server_end == std::wstring_view::npos) {
        return native;
    }
    const size_t share_end = view.find_first_of(L"\\/", server_end + 1);
    const size_t root_end = (share_end == std::wstring_view::npos) ? view.size() : share_end;
    std::wstring root(native.substr(0, root_end));
    for (wchar_t& ch : root) {
        if (ch == L'/') {
            ch = L'\\';
        }
    }
    if (share_end == std::wstring_view::npos) {
        return root;
    }
    const fs::path rest(native.substr(share_end));
    return root + rest.lexically_normal().native();
}
#endif
}  // namespace

bool is_unc_path(const fs::path& path)
{
#if OS_WINDOWS
    const std::wstring& str = path.native();
    return (str.size() >= 2 && (str[0] == str[1]) && (str[0] == '\\' || str[0] == '/'));
#else
    (void)path;
    return false;
#endif
}

bool is_platform_absolute(const fs::path& path)
{
#if OS_WINDOWS
    return path.is_absolute() || is_unc_path(path);
#else
    return path.is_absolute();
#endif
}

ErrorCode absolute_native(const fs::path& path, fs::path& out)
{
#if OS_WINDOWS
    return windows_get_full_path(path, out);
#else
    std::error_code ec;
    out = fs::absolute(path, ec);
    if (ec) {
        return to_error_code(ec);
    }
    out = out.lexically_normal();
    return ERR_COMM_SUCCESS;
#endif
}

fs::path normalize_native(const fs::path& path)
{
#if OS_WINDOWS
    return normalize_windows_native(path.native());
#else
    return path.lexically_normal();
#endif
}

ErrorCode remove_directory_native(const fs::path& path)
{
#if OS_WINDOWS
    if (!::RemoveDirectoryW(path.native().c_str())) {
        const std::error_code ec(static_cast<int>(::GetLastError()), std::system_category());
        return to_error_code(ec);
    }
    return ERR_COMM_SUCCESS;
#else
    std::error_code ec;
    (void)fs::remove(path, ec);
    return to_error_code(ec);
#endif
}

bool is_path_too_long_utf8(std::string_view path)
{
#if OS_WINDOWS
    // Windows 路径长度按 UTF-16 码元计算，不能直接用 UTF-8 字节数。
    const int wide_length = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, path.data(), static_cast<int>(path.size()), nullptr, 0);
    if (wide_length <= 0) {
        // 无法转换的路径不可能被 Windows API 使用，按“过长”处理。
        return true;
    }
    return static_cast<size_t>(wide_length) > kMaxPathLong;
#else
    return path.length() > kMaxPathStd;
#endif
}

}  // namespace origin::filesystem::detail
