/**
 * @file strings.h
 * @brief 字符串工具。
 */
#ifndef ORIGIN_STRINGS_STRINGS_H
#define ORIGIN_STRINGS_STRINGS_H

#include <cstdarg>
#include <string>
#include <type_traits>

#include "origin/common/types/error_code_types.h"
#include "origin/common/types/type_traits.h"

#include "origin/utils/utils_api.h"

namespace origin::strings {
[[nodiscard]] UTILS_API ErrorCode va_list_to_string(const char* format,
                                                    va_list args,
                                                    std::string& out);
UTILS_API bool string_is_null_or_empty(const char* str);

/**
 * @brief 将 va_list 按格式串格式化为字符串（值返回）
 * @return 格式化结果；失败时返回空串
 * @note 忽略错误原因；需要时调用上面的 ErrorCode 版本
 */
[[nodiscard]] UTILS_API std::string va_list_to_string(const char* format, va_list args);

template <typename T, std::enable_if_t<origin::type_traits::is_convertible_to_string_v<T>, int> = 0>
std::string type_to_string(const T& type)
{
    std::string msg;
    if constexpr (origin::type_traits::is_direct_string_type_v<T>) {
        msg = std::string(type);
    } else if constexpr (origin::type_traits::is_numeric_type_v<T>) {
        msg = std::to_string(type);
    }
    return msg;
}

}  // namespace origin::strings

#endif  // ORIGIN_STRINGS_STRINGS_H
