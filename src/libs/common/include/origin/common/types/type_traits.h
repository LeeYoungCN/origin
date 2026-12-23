/**
 * @file type_traits.h
 * @brief 类型到字符串的编译期特性。
 */
#ifndef COMMON_TYPES_TYPE_TRAITS_H
#define COMMON_TYPES_TYPE_TRAITS_H

// 必要的标准库头文件
#include <string>
#include <string_view>
#include <type_traits>

/**
 * @brief  自定义类型特性：判断类型是否可转换为字符串（字符串类 + 数字类）
 * @note   兼容 C++17 及以上，支持：
 *         1. 字符串类：const char*、char*、std::string、std::string_view
 *         2. 数字类：int、long、long long、unsigned 系列、float、double、long double
 */

namespace origin::type_traits {  // 放入项目公共命名空间，避免命名冲突

// -------------------------- 内部辅助：移除 const/volatile/引用 修饰（C++17
// 及以上）--------------------------
template <typename T>
using RemoveCvRefT = std::remove_cv_t<std::remove_reference_t<T>>;

// -------------------------- 子特性 1：判断是否为直接字符串类类型（可直接转换为
// std::string）--------------------------
template <typename T>
struct IsDirectStringType
    : std::integral_constant<bool,
                             std::is_same_v<RemoveCvRefT<T>, const char*> ||
                                 std::is_same_v<RemoveCvRefT<T>, char*> ||
                                 std::is_same_v<RemoveCvRefT<T>, std::string_view> ||
                                 std::is_same_v<RemoveCvRefT<T>, std::string>> {};

/**
 * @brief  简化别名：直接字符串类型判断结果（true/false）
 * @tparam T  待判断的类型
 */
template <typename T>
constexpr bool kIsDirectStringTypeV = IsDirectStringType<T>::value;

// -------------------------- 子特性 2：判断是否为支持 std::to_string 的数字类型
// --------------------------
template <typename T>
struct IsNumericType
    : std::integral_constant<
          bool,
          std::is_same_v<RemoveCvRefT<T>, int> || std::is_same_v<RemoveCvRefT<T>, long> ||
              std::is_same_v<RemoveCvRefT<T>, long long> ||
              std::is_same_v<RemoveCvRefT<T>, unsigned int> ||
              std::is_same_v<RemoveCvRefT<T>, unsigned long> ||
              std::is_same_v<RemoveCvRefT<T>, unsigned long long> ||
              std::is_same_v<RemoveCvRefT<T>, float> || std::is_same_v<RemoveCvRefT<T>, double> ||
              std::is_same_v<RemoveCvRefT<T>, long double>> {};

/**
 * @brief  简化别名：数字类型判断结果（true/false）
 * @tparam T  待判断的类型
 */
template <typename T>
constexpr bool kIsNumericTypeV = IsNumericType<T>::value;

// -------------------------- 组合特性：判断是否为可转换为字符串的类型（字符串类 OR
// 数字类）--------------------------
template <typename T>
struct IsConvertibleToString
    : std::integral_constant<bool, kIsDirectStringTypeV<T> || kIsNumericTypeV<T>> {};

/**
 * @brief  简化别名：可字符串化类型判断结果（true/false）【日常开发优先使用该别名】
 * @tparam T  待判断的类型
 */
template <typename T>
constexpr bool kIsConvertibleToStringV = IsConvertibleToString<T>::value;

}  // namespace origin::type_traits

#endif  // COMMON_TYPES_TYPE_TRAITS_H
