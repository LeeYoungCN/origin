/**
 * @file utf8.cpp
 * @brief UTF-8 校验与宽字符串转换的实现。
 * @details is_valid_utf8 按严格 UTF-8 校验；Windows 使用 MultiByteToWideChar /
 *          WideCharToMultiByte（CP_UTF8 + 严格错误模式）；POSIX 不需要 wide 转换，
 *          保留占位实现以保证接口在各平台都存在。
 */
#include "detail/utf8.hpp"

#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// 先引入 windows.h：SDK 的 minwinbase.h 等头依赖它带进来的 PCONTEXT 等基础类型，
// 单独包含上面的细分头会编译失败。include-cleaner 看不到这种传递依赖关系。
#include <windows.h>  // NOLINT(misc-include-cleaner)

#include <errhandlingapi.h>
#include <minwindef.h>
#include <stringapiset.h>
#include <winerror.h>
#include <winnls.h>

#include <limits>
#include <utility>

#endif

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "origin/common/debug/debug_logger.h"

namespace origin::utf8 {

// 严格校验 UTF-8。UTF-8 的字节形状：
//   1 字节：0xxxxxxx                            U+0000..U+007F
//   2 字节：110xxxxx 10xxxxxx                   U+0080..U+07FF
//   3 字节：1110xxxx 10xxxxxx 10xxxxxx          U+0800..U+FFFF
//   4 字节：11110xxx 10xxxxxx 10xxxxxx 10xxxxxx U+10000..U+10FFFF
// 除了形状，还要拒绝 overlong、UTF-16 代理区和超出 U+10FFFF 的码点。
// 本函数只校验编码，不检查 NUL、路径长度或平台限制。
bool is_valid_utf8(std::string_view utf8) noexcept
{
    size_t i = 0;
    while (i < utf8.size()) {
        const auto lead = static_cast<unsigned char>(utf8[i]);
        if (lead < 0x80U) {  // ASCII：单字节，直接前进。
            ++i;
            continue;
        }

        // 由 lead 的高位确定序列长度，并取出低位的初始码点。
        size_t length = 0;
        uint32_t codePoint = 0;
        if ((lead & 0xE0U) == 0xC0U) {  // 110xxxxx：2 字节
            length = 2;
            codePoint = lead & 0x1FU;
        } else if ((lead & 0xF0U) == 0xE0U) {  // 1110xxxx：3 字节
            length = 3;
            codePoint = lead & 0x0FU;
        } else if ((lead & 0xF8U) == 0xF0U) {  // 11110xxx：4 字节
            length = 4;
            codePoint = lead & 0x07U;
        } else {
            // 0x80-0xBF 是孤立续字节；0xF8-0xFF 不是合法 lead。
            if (lead >= 0x80U && lead <= 0xBFU) {
                ORIGIN_DEBUG_ERR(
                    "Invalid UTF-8. Isolated continuation byte. offset: {}, byte: 0x{:02X}, size: "
                    "{}.",
                    i,
                    static_cast<unsigned>(lead),
                    utf8.size());
            } else {
                ORIGIN_DEBUG_ERR(
                    "Invalid UTF-8. Invalid lead byte. offset: {}, byte: 0x{:02X}, size: {}.",
                    i,
                    static_cast<unsigned>(lead),
                    utf8.size());
            }
            return false;
        }

        if (i + length > utf8.size()) {
            // 剩余字节数不够，序列被截断。
            ORIGIN_DEBUG_ERR(
                "Invalid UTF-8. Truncated sequence. offset: {}, remaining: {}, size: {}.",
                i,
                utf8.size() - i,
                utf8.size());
            return false;
        }

        // 续字节必须是 10xxxxxx，低 6 位依次拼进码点。
        for (size_t k = 1; k < length; ++k) {
            const auto continuation = static_cast<unsigned char>(utf8[i + k]);
            if ((continuation & 0xC0U) != 0x80U) {
                ORIGIN_DEBUG_ERR(
                    "Invalid UTF-8. Invalid continuation byte. offset: {}, byte: 0x{:02X}, size: "
                    "{}.",
                    i + k,
                    static_cast<unsigned>(continuation),
                    utf8.size());
                return false;
            }
            codePoint = (codePoint << 6) | (continuation & 0x3FU);
        }

        // overlong：用比实际需要更长的字节数编码同一个码点。
        // 例如 C0 80 表示 U+0000，属于非法编码。
        const bool overlong = (length == 2 && codePoint < 0x80U) ||
                              (length == 3 && codePoint < 0x800U) ||
                              (length == 4 && codePoint < 0x10000U);
        if (overlong) {
            ORIGIN_DEBUG_ERR(
                "Invalid UTF-8. Overlong encoding. offset: {}, code point: U+{:04X}, size: {}.",
                i,
                static_cast<unsigned>(codePoint),
                utf8.size());
            return false;
        }

        // U+D800..U+DFFF 是 UTF-16 代理区，不能出现在 UTF-8 中。
        if (codePoint >= 0xD800U && codePoint <= 0xDFFFU) {
            ORIGIN_DEBUG_ERR(
                "Invalid UTF-8. Surrogate code point. offset: {}, code point: U+{:04X}, size: {}.",
                i,
                static_cast<unsigned>(codePoint),
                utf8.size());
            return false;
        }

        // U+10FFFF 是 Unicode 码点的上限。
        if (codePoint > 0x10FFFFU) {
            ORIGIN_DEBUG_ERR(
                "Invalid UTF-8. Code point out of range. offset: {}, code point: U+{:04X}, size: "
                "{}.",
                i,
                static_cast<unsigned>(codePoint),
                utf8.size());
            return false;
        }

        i += length;
    }
    return true;
}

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
