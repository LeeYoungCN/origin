/**
 * @file log_format.hpp
 * @brief 文件系统调试日志字段（KV）格式化的内部辅助。
 * @details 仅供 Utils 内部使用；日志中的字符串值加双引号，数字与布尔值裸写，
 *          形如 `key="value"`、`key=3`、`key=false`。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP

#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>

namespace origin::filesystem::detail {

/**
 * @brief 把键值对格式化为日志字段。
 * @tparam Type 字段值类型；算术类型（数字、布尔）裸写，其余类型加双引号。
 * @param key 字段名，调用方保证只含 `[A-Za-z0-9_.-]`。
 * @param value 字段值；字符串与字符串视图按 UTF-8 文本输出。
 * @return 算术类型形如 `key=3`、`key=false`，其他形如 `key="value"`；
 *         当前只加双引号，转义规则后续统一在此实现。
 */
template <typename Type>
std::string format_log_field(std::string_view key, const Type& value)
{
    if constexpr (std::is_arithmetic_v<Type>) {
        return std::format("{}={}", key, value);
    } else {
        return std::format(R"({}="{}")", key, value);
    }
}

/**
 * @brief 把原生文件系统路径格式化为日志字段 `key="<UTF-8 路径>"`。
 * @param key 字段名，调用方保证只含 `[A-Za-z0-9_.-]`。
 * @param path 原生文件系统路径。
 * @return 形如 `key="<UTF-8 路径>"`；路径无法转为 UTF-8 时返回 `key="<invalid path>"`。
 * @note 路径转 UTF-8 失败时 path_to_utf8 会记录一条 ERR 日志。
 */
std::string format_path_field(std::string_view key, const std::filesystem::path& path);

/**
 * @brief 把目录路径与递归标志格式化为日志定位文本。
 * @param path 目录路径（UTF-8 文本）。
 * @param recursive 是否递归创建。
 * @return 形如 `directory="<路径>", recursive=false` 的文本。
 */
std::string format_directory_param(std::string_view path, bool recursive);

/**
 * @brief 把原生目录路径与递归标志格式化为日志定位文本。
 * @param fs_path 原生文件系统路径。
 * @param recursive 是否递归创建。
 * @return 形如 `directory="<UTF-8 路径>", recursive=false`；路径无法转为 UTF-8 时
 *         路径部分为 `<invalid path>`。
 * @note 路径转 UTF-8 失败时 path_to_utf8 会记录一条 ERR 日志。
 */
std::string format_directory_path_param(const std::filesystem::path& fs_path, bool recursive);
}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP
