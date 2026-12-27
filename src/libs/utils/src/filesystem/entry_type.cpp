/**
 * @file entry_type.cpp
 * @brief 文件系统入口实现。
 */

#include <filesystem>
#include <string_view>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace fs = std::filesystem;

namespace origin::filesystem {

ErrorCode get_entry_type(std::string_view path, EntryType& out)
{
    constexpr std::string_view kOperation = "Get entry type";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERROR("{} failed: native path conversion failed. {}. {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_PATH_UTF8_INVALID),
                           format_kv_field("path", path));
        return ERR_FILESYS_PATH_UTF8_INVALID;
    }

    return detail::get_entry_type(fs_path, out, format_kv_field("path", path));
}

EntryType get_entry_type(std::string_view path)
{
    EntryType type = EntryType::Unknown;
    (void)get_entry_type(path, type);
    return type;
}

}  // namespace origin::filesystem
