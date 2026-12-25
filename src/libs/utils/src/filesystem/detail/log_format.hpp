/**
 * @file log_format.hpp
 * @brief 文件系统调试日志路径字段格式化的内部辅助。
 * @details 仅供 Utils 内部使用；KV 字段本身由 `origin::format_kv_field` 生成，
 *          本文件只提供原生路径转 UTF-8 后格式化为日志字段的辅助。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP

#include <filesystem>
#include <string>
#include <string_view>

#include "origin/common/format/kv.hpp"

#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem::detail {

/**
 * @brief 把原生文件系统路径格式化为日志字段 `key="<UTF-8 路径>"`。
 * @param key 字段名，调用方保证只含 `[A-Za-z0-9_.-]`。
 * @param path 原生文件系统路径。
 * @return 形如 `key="<UTF-8 路径>"`；路径无法转为 UTF-8 时返回 `key="<invalid path>"`。
 * @note 路径转 UTF-8 失败时 path_to_utf8 会记录一条 ERR 日志。
 */
inline std::string format_path_field(std::string_view key, const std::filesystem::path& path)
{
    std::string path_text;
    if (!path_to_utf8(path, path_text)) {
        return format_kv_field(key, "<invalid path>");
    }

    return format_kv_field(key, path_text);
}

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP
