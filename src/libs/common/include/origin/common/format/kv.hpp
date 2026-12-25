/**
 * @file kv.hpp
 * @brief 键值字段（KV）格式化辅助。
 * @details 供日志与文本输出拼装 `key=value` 形式的字段，不依赖任何日志组件；
 *          字符串值加双引号，数字与布尔值裸写，形如 `key="value"`、`key=3`、`key=false`。
 */
#ifndef ORIGIN_COMMON_FORMAT_KV_HPP
#define ORIGIN_COMMON_FORMAT_KV_HPP

#include <format>
#include <string>
#include <string_view>
#include <type_traits>

namespace origin {

/**
 * @brief 把单个键值对格式化为 KV 字段文本。
 * @tparam Type 字段值类型；算术类型（数字、布尔）裸写，其余类型加双引号。
 * @param key 字段名，调用方保证只含 `[A-Za-z0-9_.-]`。
 * @param value 字段值；字符串与字符串视图按 UTF-8 文本输出。
 * @return 算术类型形如 `key=3`、`key=false`，其他形如 `key="value"`；
 *         当前只加双引号，转义规则后续按 docs/guide/log_format.md 第 4 节补齐。
 */
template <typename Type>
std::string format_kv_field(std::string_view key, const Type& value)
{
    if constexpr (std::is_arithmetic_v<Type>) {
        return std::format("{}={}", key, value);
    } else {
        return std::format(R"({}="{}")", key, value);
    }
}

}  // namespace origin

#endif  // ORIGIN_COMMON_FORMAT_KV_HPP
