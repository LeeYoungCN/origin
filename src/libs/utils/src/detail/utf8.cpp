/**
 * @file utf8.cpp
 * @brief UTF-8 校验与宽字符串转换的实现。
 * @details is_valid_utf8 按严格 UTF-8 校验；Windows 使用 MultiByteToWideChar /
 *          WideCharToMultiByte（CP_UTF8 + 严格错误模式）；POSIX 按 UTF-32 手写
 *          UTF-8 与 wide 的互转。
 */
#include "detail/utf8.hpp"

#include "origin/common/format/kv.hpp"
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

#include <cstdint>
#include <limits>
#endif

#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <utility>

#include "origin/common/debug/debug_logger.hpp"

namespace {
using origin::format_kv_field;

// 从 index 解码一个 UTF-8 码点。成功时 index 前进；失败时 index 不变，并记录原因。
bool decode_one(std::string_view utf8, size_t& index, char32_t& code_point)
{
    const auto lead = static_cast<unsigned char>(utf8[index]);
    if (lead < 0x80U) {  // ASCII：单字节，直接前进。
        code_point = lead;
        ++index;
        return true;
    }

    // 由 lead 的高位确定序列长度，并取出低位的初始码点。
    size_t length = 0;
    char32_t value = 0;
    char32_t min_value = 0;
    if ((lead & 0xE0U) == 0xC0U) {
        length = 2;
        value = lead & 0x1FU;
        min_value = 0x80U;
    } else if ((lead & 0xF0U) == 0xE0U) {
        length = 3;
        value = lead & 0x0FU;
        min_value = 0x800U;
    } else if ((lead & 0xF8U) == 0xF0U) {
        length = 4;
        value = lead & 0x07U;
        min_value = 0x10000U;
    } else {
        // 0x80-0xBF 是孤立续字节；0xF8-0xFF 不是合法 lead。
        if (lead >= 0x80U && lead <= 0xBFU) {
            ORIGIN_DEBUG_ERROR(
                "Decode UTF-8 failed. {}. {}, {}, {}.",
                format_kv_field("message", "Isolated continuation byte"),
                format_kv_field("offset", index),
                format_kv_field("byte", std::format("0x{:02X}", static_cast<unsigned>(lead))),
                format_kv_field("utf8_size", utf8.size()));
        } else {
            ORIGIN_DEBUG_ERROR(
                "Decode UTF-8 failed. {}. {}, {}, {}.",
                format_kv_field("message", "Invalid lead byte"),
                format_kv_field("offset", index),
                format_kv_field("byte", std::format("0x{:02X}", static_cast<unsigned>(lead))),
                format_kv_field("utf8_size", utf8.size()));
        }
        return false;
    }

    if (index + length > utf8.size()) {
        // 剩余字节数不够，序列被截断。
        ORIGIN_DEBUG_ERROR("Decode UTF-8 failed. {}. {}, {}, {}.",
                           format_kv_field("message", "Truncated sequence"),
                           format_kv_field("offset", index),
                           format_kv_field("remaining", utf8.size() - index),
                           format_kv_field("utf8_size", utf8.size()));
        return false;
    }

    // 续字节必须是 10xxxxxx，低 6 位依次拼进码点。
    for (size_t k = 1; k < length; ++k) {
        const auto continuation = static_cast<unsigned char>(utf8[index + k]);
        if ((continuation & 0xC0U) != 0x80U) {
            ORIGIN_DEBUG_ERROR(
                "Decode UTF-8 failed. {}. {}, {}, {}.",
                format_kv_field("message", "Invalid continuation byte"),
                format_kv_field("offset", index + k),
                format_kv_field("byte",
                                std::format("0x{:02X}", static_cast<unsigned>(continuation))),
                format_kv_field("utf8_size", utf8.size()));
            return false;
        }
        value = (value << 6) | (continuation & 0x3FU);
    }

    // min_value 是当前字节数能表示的最小码点。value 小于它，说明这个码点
    // 本可以用更少的字节表示，例如 C0 80 把 U+0000 编成了 2 字节。
    if (value < min_value) {
        ORIGIN_DEBUG_ERROR(
            "Decode UTF-8 failed. {}. {}, {}, {}.",
            format_kv_field("message", "Overlong encoding"),
            format_kv_field("offset", index),
            format_kv_field("code_point", std::format("U+{:04X}", static_cast<unsigned>(value))),
            format_kv_field("utf8_size", utf8.size()));
        return false;
    }

    // U+D800..U+DFFF 是 UTF-16 代理区，不能出现在 UTF-8 中。
    if (value >= 0xD800U && value <= 0xDFFFU) {
        ORIGIN_DEBUG_ERROR(
            "Decode UTF-8 failed. {}. {}, {}, {}.",
            format_kv_field("message", "Surrogate code point"),
            format_kv_field("offset", index),
            format_kv_field("code_point", std::format("U+{:04X}", static_cast<unsigned>(value))),
            format_kv_field("utf8_size", utf8.size()));
        return false;
    }

    // U+10FFFF 是 Unicode 码点的上限。
    if (value > 0x10FFFFU) {
        ORIGIN_DEBUG_ERROR(
            "Decode UTF-8 failed. {}. {}, {}, {}.",
            format_kv_field("message", "Code point out of range"),
            format_kv_field("offset", index),
            format_kv_field("code_point", std::format("U+{:04X}", static_cast<unsigned>(value))),
            format_kv_field("utf8_size", utf8.size()));
        return false;
    }
    code_point = value;
    index += length;
    return true;
}

#if !OS_WINDOWS
// 将一个 Unicode 码点编码为 UTF-8 并追加到 out。
void append_utf8(char32_t code_point, std::string& out)
{
    if (code_point < 0x80U) {
        out.push_back(static_cast<char>(code_point));
    } else if (code_point < 0x800U) {
        out.push_back(static_cast<char>(0xC0U | (code_point >> 6)));
        out.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
    } else if (code_point < 0x10000U) {
        out.push_back(static_cast<char>(0xE0U | (code_point >> 12)));
        out.push_back(static_cast<char>(0x80U | ((code_point >> 6) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
    } else {
        out.push_back(static_cast<char>(0xF0U | (code_point >> 18)));
        out.push_back(static_cast<char>(0x80U | ((code_point >> 12) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | ((code_point >> 6) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
    }
}
#endif
}  // namespace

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
        char32_t code_point = 0;
        if (!decode_one(utf8, i, code_point)) {
            return false;
        }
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
        ORIGIN_DEBUG_ERROR("Convert UTF-8 to wide failed. {}. {}.",
                           format_kv_field("message", "Input too large"),
                           format_kv_field("utf8_size", utf8.size()));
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
        ORIGIN_DEBUG_ERROR("Convert UTF-8 to wide failed. {}. {}.",
                           format_kv_field("message", "Invalid UTF-8 input"),
                           format_kv_field("utf8_size", utf8.size()));
    } else {
        ORIGIN_DEBUG_ERROR("Convert UTF-8 to wide failed. {}, {}. {}.",
                           format_kv_field("message", "MultiByteToWideChar failed"),
                           format_kv_field("error", error),
                           format_kv_field("utf8_size", utf8.size()));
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
        ORIGIN_DEBUG_ERROR("Convert wide to UTF-8 failed. {}. {}.",
                           format_kv_field("message", "Input too large"),
                           format_kv_field("wide_size", wide.size()));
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
        ORIGIN_DEBUG_ERROR("Convert wide to UTF-8 failed. {}. {}.",
                           format_kv_field("message", "Invalid UTF-16 input"),
                           format_kv_field("wide_size", wide.size()));
    } else {
        ORIGIN_DEBUG_ERROR("Convert wide to UTF-8 failed. {}, {}. {}.",
                           format_kv_field("message", "WideCharToMultiByte failed"),
                           format_kv_field("error", error),
                           format_kv_field("wide_size", wide.size()));
    }
    return false;
}

#else   // !OS_WINDOWS

static_assert(sizeof(wchar_t) == 4, "POSIX wchar_t must be UTF-32");

bool utf8_to_wide(std::string_view utf8, std::wstring& out)
{
    if (utf8.empty()) {
        out.clear();
        return true;
    }

    // POSIX 的 wchar_t 是 UTF-32，逐码点解码即可。
    std::wstring result;
    result.reserve(utf8.size());
    size_t i = 0;
    while (i < utf8.size()) {
        char32_t code_point = 0;
        if (!decode_one(utf8, i, code_point)) {
            return false;
        }
        result.push_back(static_cast<wchar_t>(code_point));
    }
    out = std::move(result);
    return true;
}

bool wide_to_utf8(std::wstring_view wide, std::string& out)
{
    if (wide.empty()) {
        out.clear();
        return true;
    }

    // POSIX 的 wchar_t 是 UTF-32，每个 wchar_t 就是一个码点。
    std::string result;
    result.reserve(wide.size());
    for (size_t i = 0; i < wide.size(); ++i) {
        const auto code_point = static_cast<char32_t>(wide[i]);

        if (code_point >= 0xD800U && code_point <= 0xDFFFU) {
            ORIGIN_DEBUG_ERROR(
                "Convert wide to UTF-8 failed. {}. {}, {}, {}.",
                format_kv_field("message", "Surrogate code point"),
                format_kv_field("offset", i),
                format_kv_field("code_point",
                                std::format("U+{:04X}", static_cast<unsigned>(code_point))),
                format_kv_field("wide_size", wide.size()));
            return false;
        }

        if (code_point > 0x10FFFFU) {
            ORIGIN_DEBUG_ERROR(
                "Convert wide to UTF-8 failed. {}. {}, {}, {}.",
                format_kv_field("message", "Code point out of range"),
                format_kv_field("offset", i),
                format_kv_field("code_point",
                                std::format("U+{:04X}", static_cast<unsigned>(code_point))),
                format_kv_field("wide_size", wide.size()));
            return false;
        }

        append_utf8(code_point, result);
    }
    out = std::move(result);
    return true;
}
#endif  // OS_WINDOWS
}  // namespace origin::utf8
