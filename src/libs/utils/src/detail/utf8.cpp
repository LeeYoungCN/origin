/**
 * @file utf8.cpp
 * @brief UTF-8 与宽字符串转换的实现。
 * @details Windows 使用 MultiByteToWideChar / WideCharToMultiByte（CP_UTF8 + 严格错误模式）；
 *          POSIX 不需要 wide 转换，保留占位实现以保证接口在各平台都存在。
 */
#include "detail/utf8.hpp"

#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// 先引入 windows.h：SDK 的 minwinbase.h 等头依赖它带进来的 PCONTEXT 等基础类型，
// 单独包含上面的细分头会编译失败。include-cleaner 看不到这种传递依赖关系。
#include <windows.h> // NOLINT(misc-include-cleaner)

#include <errhandlingapi.h>
#include <minwindef.h>
#include <stringapiset.h>
#include <winerror.h>
#include <winnls.h>

#include <cstddef>
#include <limits>
#include <utility>

#endif

#include <cstdint>
#include <string>
#include <string_view>

#include "origin/common/debug/debug_logger.h"

namespace origin::utf8 {
#if OS_WINDOWS

bool utf8_to_wide(std::string_view utf8, std::wstring& out)
{
    if (utf8.empty()) {
        out.clear();
        return true;
    }

    if (utf8.size() > static_cast<size_t>(std::numeric_limits<int32_t>::max())) {
        ORIGIN_DEBUG_ERR("UTF8 to wide failed. Input too large. size: {}.", utf8.size());
        return false;
    }

    const int32_t length = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);

    if (length > 0) {
        std::wstring result(static_cast<size_t>(length), L'\0');

        if (MultiByteToWideChar(CP_UTF8,
                                MB_ERR_INVALID_CHARS,
                                utf8.data(),
                                static_cast<int>(utf8.size()),
                                result.data(),
                                length) == length) {
            out = std::move(result);
            return true;
        }
    }

    if (const DWORD error = GetLastError(); error == ERROR_NO_UNICODE_TRANSLATION) {
        ORIGIN_DEBUG_ERR("UTF8 to wide failed. Invalid UTF-8 input. size: {}.", utf8.size());
    } else {
        ORIGIN_DEBUG_ERR("UTF8 to wide failed. MultiByteToWideChar failed. size: {}, error: {}.",
                         utf8.size(),
                         error);
    }
    return false;
}

bool wide_to_utf8(std::wstring_view wide, std::string& out)
{
    if (wide.empty()) {
        out.clear();
        return true;
    }

    if (wide.size() > static_cast<size_t>(std::numeric_limits<int32_t>::max())) {
        ORIGIN_DEBUG_ERR("Wide to utf8 failed. Input too large. size: {}.", wide.size());
        return false;
    }

    const int32_t length = WideCharToMultiByte(CP_UTF8,
                                               WC_ERR_INVALID_CHARS,
                                               wide.data(),
                                               static_cast<int32_t>(wide.size()),
                                               nullptr,
                                               0,
                                               nullptr,
                                               nullptr);

    if (length > 0) {
        std::string result(static_cast<size_t>(length), '\0');

        if (WideCharToMultiByte(CP_UTF8,
                                WC_ERR_INVALID_CHARS,
                                wide.data(),
                                static_cast<int32_t>(wide.size()),
                                result.data(),
                                length,
                                nullptr,
                                nullptr) == length) {
            out = std::move(result);
            return true;
        }
    }

    if (const DWORD error = GetLastError(); error == ERROR_NO_UNICODE_TRANSLATION) {
        ORIGIN_DEBUG_ERR("Wide to utf8 failed. Invalid UTF-16 input. size: {}.", wide.size());
    } else {
        ORIGIN_DEBUG_ERR("Wide to utf8 failed. WideCharToMultiByte failed. size: {}, error: {}.",
                         wide.size(),
                         error);
    }
    return false;
}

#else

bool utf8_to_wide(std::string_view utf8, std::wstring& out)
{
    // POSIX 的 fs::path 直接使用字节序列，不需要 wide 转换；
    // 保留占位实现，保证接口在各平台都存在。
    (void)utf8;
    (void)out;
    return false;
}

bool wide_to_utf8(std::wstring_view wide, std::string& out)
{
    // POSIX 的 fs::path 直接使用字节序列，不需要 wide 转换；
    // 保留占位实现，保证接口在各平台都存在。
    (void)wide;
    (void)out;
    return false;
}
#endif  // OS_WINDOWS
}  // namespace origin::utf8
