#ifndef ORIGIN_UTILS_DETAIL_UTF8_HPP
#define ORIGIN_UTILS_DETAIL_UTF8_HPP

#include <string>
#include <string_view>

/// @brief 将 UTF-8 字符串转换为宽字符串。
/// @param utf8 输入 UTF-8 字符串。
/// @param out 成功时写入宽字符串；失败时保持不变。
/// @return 成功返回 true；输入含非法 UTF-8 或超出可表示范围时返回 false。
/// @note 空输入会清空 out 并返回 true。仅 Windows 实现（wchar_t 为 2 字节，按 UTF-16
///       处理）；POSIX 的 fs::path 直接使用字节序列，占位实现返回 false。
bool utf8_to_wide(std::string_view utf8, std::wstring& out);

/// @brief 将宽字符串按严格 UTF-16 语义转换为 UTF-8。
/// @param wide 输入宽字符串；Windows 上 wchar_t 为 2 字节，按 UTF-16 处理。
/// @param out 成功时写入 UTF-8 结果；失败时保持不变。
/// @return 成功返回 true；输入含孤立代理（非法 UTF-16）或超出可表示范围时返回 false。
/// @note 空输入会清空 out 并返回 true。仅 Windows 实现；POSIX 下的 fs::path
///       直接使用字节序列，占位实现返回 false。
bool wide_to_utf8(std::wstring_view wide, std::string& out);

#endif  // ORIGIN_UTILS_DETAIL_UTF8_HPP
