/**
 * @file utf8.hpp
 * @brief UTF-8 校验与宽字符串之间的内部转换。
 * @details 仅供 Utils 内部使用。is_valid_utf8 做严格 UTF-8 校验；Windows 上
 *          wchar_t 为 2 字节，按 UTF-16 处理；POSIX 的 fs::path 直接使用字节序列，
 *          wide 转换保留占位实现。
 */
#ifndef ORIGIN_UTILS_DETAIL_UTF8_HPP
#define ORIGIN_UTILS_DETAIL_UTF8_HPP

#include <string>
#include <string_view>

namespace origin::utf8 {

/**
 * @brief 判断输入是否为严格合法的 UTF-8。
 * @param utf8 待校验字节串；允许空串和嵌入 NUL。
 * @return 合法返回 true；否则 false。
 * @note 拒绝 overlong、UTF-16 代理区和超出 U+10FFFF 的码点。
 */
[[nodiscard]] bool is_valid_utf8(std::string_view utf8) noexcept;

/**
 * @brief 将 UTF-8 字符串转换为宽字符串。
 * @param utf8 输入 UTF-8 字符串。
 * @param out 成功时写入宽字符串；失败时保持不变。
 * @return 成功返回 true；输入含非法 UTF-8 或超出可表示范围时返回 false。
 * @note Windows 实现中空输入会清空 out 并返回 true；POSIX 占位实现始终返回 false。
 */
[[nodiscard]] bool utf8_to_wide(std::string_view utf8, std::wstring& out);

/**
 * @brief 将宽字符串按严格 UTF-16 语义转换为 UTF-8。
 * @param wide 输入宽字符串；Windows 上 wchar_t 为 2 字节，按 UTF-16 处理。
 * @param out 成功时写入 UTF-8 结果；失败时保持不变。
 * @return 成功返回 true；输入含孤立代理（非法 UTF-16）或超出可表示范围时返回 false。
 * @note Windows 实现中空输入会清空 out 并返回 true；POSIX 占位实现始终返回 false。
 */
[[nodiscard]] bool wide_to_utf8(std::wstring_view wide, std::string& out);
}  // namespace origin::utf8

#endif  // ORIGIN_UTILS_DETAIL_UTF8_HPP
