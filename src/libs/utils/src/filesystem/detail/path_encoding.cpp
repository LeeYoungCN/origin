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

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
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

    bool converted = false;
#if OS_WINDOWS
    std::wstring wide;
    converted = utf8::utf8_to_wide(utf8, wide);
    if (converted) {
        out = fs::path(std::move(wide));
    }
#else
    // POSIX 上 fs::path 直接保存字节串，不需要 wide 转换。
    converted = utf8::is_valid_utf8(utf8);
    if (converted) {
        out = fs::path(std::string(utf8));
    }
#endif

    if (!converted) {
        ORIGIN_DEBUG_ERROR("UTF-8 to path failed. {}. {}.",
                           format_error_code(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("utf8_size", utf8.size()));
        return false;
    }
    return true;
}

bool path_to_utf8(const std::filesystem::path& path, std::string& out)
{
    std::string result;
    bool converted = false;
#if OS_WINDOWS
    converted = utf8::wide_to_utf8(path.native(), result);
#else
    // POSIX 上返回原生字节串，不保证是合法 UTF-8。
    result = path.native();
    converted = utf8::is_valid_utf8(result);
#endif

    if (!converted) {
        ORIGIN_DEBUG_ERROR("Path to UTF-8 failed. {}. {}.",
                           format_error_code(ERR_FILESYS_PATH_ENCODE_FAILED),
                           format_kv_field("native_path_size", path.native().size()));
        return false;
    }
    out = std::move(result);
    return true;
}

}  // namespace origin::filesystem::detail
