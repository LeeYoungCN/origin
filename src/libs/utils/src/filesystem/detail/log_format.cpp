/**
 * @file log_format.cpp
 * @brief 文件系统调试日志字段（KV）格式化的实现。
 */
#include "filesystem/detail/log_format.hpp"

#include <filesystem>
#include <format>
#include <string>
#include <string_view>

#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem::detail {

std::string format_log_field(std::string_view key, std::string_view value)
{
    return std::format(R"({}="{}")", key, value);
}

std::string format_path_field(const std::filesystem::path& path, std::string_view key)
{
    std::string path_text;
    if (!path_to_utf8(path, path_text)) {
        return format_log_field(key, "<invalid path>");
    }

    return format_log_field(key, path_text);
}

}  // namespace origin::filesystem::detail
