/**
 * @file log_format.hpp
 * @brief 文件系统调试日志字段（KV）格式化的内部辅助。
 * @details 仅供 Utils 内部使用；日志中的字符串值始终加双引号，形如 `key="value"`。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP

#include <filesystem>
#include <string>
#include <string_view>

namespace origin::filesystem::detail {

/**
 * @brief 把键值对格式化为日志字段 `key="value"`。
 * @param key 字段名，调用方保证只含 `[A-Za-z0-9_.-]`。
 * @param value 字段值（UTF-8 文本）。
 * @return 形如 `key="value"` 的文本；当前只加双引号，转义规则后续统一在此实现。
 */
std::string format_log_field(std::string_view key, std::string_view value);

/**
 * @brief 把原生文件系统路径格式化为日志字段 `key="<UTF-8 路径>"`。
 * @param path 原生文件系统路径。
 * @param key 字段名，默认 `path`。
 * @return 形如 `key="<UTF-8 路径>"`；路径无法转为 UTF-8 时返回 `key="<invalid path>"`。
 * @note 路径转 UTF-8 失败时 path_to_utf8 会记录一条 ERR 日志。
 */
std::string format_path_field(const std::filesystem::path& path, std::string_view key = "path");

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP
