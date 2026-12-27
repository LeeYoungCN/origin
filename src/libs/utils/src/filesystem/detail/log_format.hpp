/**
 * @file log_format.hpp
 * @brief 文件系统调试日志路径字段格式化的内部辅助。
 * @details 仅供 Utils 内部使用；KV 字段本身由 `origin::format_kv_field` 生成，
 *          本文件只提供原生路径转 UTF-8 后格式化为日志字段的辅助。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP

#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <system_error>

#include "origin/common/format/kv.hpp"

#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem::detail {

/**
 * @brief 把原生文件系统路径格式化为日志字段 `key="<UTF-8 路径>"`。
 * @param key 字段名，调用方保证只含 `[A-Za-z0-9_.-]`。
 * @param path 原生文件系统路径。
 * @return 形如 `key="<UTF-8 路径>"`；路径无法转为 UTF-8 时返回 `key="<invalid path>"`。
 * @note 路径转 UTF-8 失败时不记录日志，由调用方结合上下文记录。
 */
inline std::string format_path_field(std::string_view key, const std::filesystem::path& path)
{
    std::string path_text;
    if (!path_to_utf8(path, path_text)) {
        return format_kv_field(key, "<invalid path>");
    }

    return format_kv_field(key, path_text);
}

/**
 * @brief 把 `std::error_code` 格式化为日志字段 `error_value=..., system_message="..."`。
 * @param ec 系统错误码。
 * @return 两个以 `, ` 分隔的 KV 字段。
 */
inline std::string format_system_error_fields(const std::error_code& ec)
{
    return std::format("{}, {}",
                       format_kv_field("error_value", ec.value()),
                       format_kv_field("system_message", ec.message()));
}

/**
 * @brief 把 IO 失败时的 `errno` 格式化为日志字段 `errno=..., system_message="..."`。
 * @param err 失败时保存的 `errno`。
 * @return 两个以 `, ` 分隔的 KV 字段。
 */
inline std::string format_io_error_fields(const int err)
{
    return std::format("{}, {}",
                       format_kv_field("errno", err),
                       format_kv_field("system_message", std::generic_category().message(err)));
}

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_LOG_FORMAT_HPP
