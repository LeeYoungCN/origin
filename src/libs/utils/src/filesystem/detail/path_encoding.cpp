/**
 * @file path_encoding.cpp
 * @brief UTF-8 字符串与原生文件系统路径转换的实现。
 * @details Windows 经 UTF-16（wide）中转，POSIX 直接使用路径字节串。
 */
#include "filesystem/detail/path_encoding.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include "origin/common/debug/debug_logger.h"
#include "origin/common/macros/compiler.h"

#include "detail/utf8.hpp"

namespace origin::filesystem::detail {
namespace fs = std::filesystem;
namespace utf8 = origin::utf8;

bool utf8_to_path(std::string_view utf8, std::filesystem::path& out)
{
    if (utf8.empty()) {
        out.clear();
        return true;
    }

#if OS_WINDOWS
    std::wstring wide;
    if (!utf8::utf8_to_wide(utf8, wide)) {
        ORIGIN_DEBUG_ERR("Path from utf8 failed. size: {}.", utf8.size());
        return false;
    }
    out = fs::path(std::move(wide));
#else
    // POSIX 上 fs::path 直接保存字节串，不需要 wide 转换。
    if (!utf8::is_valid_utf8(utf8)) {
        ORIGIN_DEBUG_ERR("Path from utf8 failed. size: {}.", utf8.size());
        return false;
    }
    out = fs::path(std::string(utf8));
#endif
    return true;
}

bool path_to_utf8(const std::filesystem::path& path, std::string& out)
{
    std::string result;
#if OS_WINDOWS
    if (!utf8::wide_to_utf8(path.native(), result)) {
        ORIGIN_DEBUG_ERR("Path to utf8 failed. size: {}.", path.native().size());
        return false;
    }
#else
    // POSIX 上返回原生字节串，不保证是合法 UTF-8。
    result = path.native();
    if (!utf8::is_valid_utf8(result)) {
        ORIGIN_DEBUG_ERR("Path to utf8 failed. size: {}.", path.native().size());
        return false;
    }
#endif
    out = std::move(result);
    return true;
}

}  // namespace origin::filesystem::detail
