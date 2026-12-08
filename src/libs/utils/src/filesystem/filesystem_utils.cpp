/**
 * @file filesystem_utils.cpp
 * @brief 文件系统入口实现。
 */

#include <filesystem>
#include <string_view>
#include <system_error>

#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace origin::filesystem {
namespace fs = std::filesystem;

EntryType get_entry_type(std::string_view path)
{
    fs::path p;

    if (!detail::utf8_to_path(path, p)) {
        ORIGIN_DEBUG_ERR("Get entry type failed. Path invalid.");
        return EntryType::UNKNOWN;
    }

    // symlink_status 不跟随链接，可保留“链接本身”的类型；用 error_code 重载避免抛异常。
    std::error_code ec;
    fs::file_status const status = fs::symlink_status(p, ec);
    if (ec) {
        // 路径中间某段不是目录时（如 "<file>/missing"），symlink_status 返回
        // ENOTDIR/ERROR_DIRECTORY；该路径不可能对应任何目录项，应按“不存在”处理，
        // 与 std::filesystem::exists 的语义及 remove/delete_dir 的幂等行为保持一致。
        if (ec == std::errc::no_such_file_or_directory || ec == std::errc::not_a_directory) {
            return EntryType::NONEXISTENT;
        }
        const auto errCode = detail::to_error_code(ec);
        ORIGIN_DEBUG_ERR("Get entry type failed. path: \"{}\", msg: {}, error: {}.",
                         path,
                         get_utils_err_msg(errCode),
                         ec.value());
        return EntryType::UNKNOWN;
    }

    switch (status.type()) {
        case fs::file_type::not_found:
            return EntryType::NONEXISTENT;
        case fs::file_type::regular:  // 普通文件
            return EntryType::FILE;
        case fs::file_type::directory:
            return EntryType::DIRECTORY;
        case fs::file_type::symlink:
            return EntryType::SYMBOL_LINK;
        case fs::file_type::character:  // 字符设备
            return EntryType::CHARACTER_DEVICE;
        case fs::file_type::block:
            return EntryType::BLOCK_DEVICE;
        case fs::file_type::fifo:
            return EntryType::FIFO;
        case fs::file_type::socket:
            return EntryType::SOCKET;
        case fs::file_type::none:
            ORIGIN_DEBUG_ERR("Get entry failed. Invalid file status. path: \"{}\".", path);
            return EntryType::UNKNOWN;
        case fs::file_type::unknown:
        default:
            ORIGIN_DEBUG_WARN("Get entry failed. Unknown entry type. path: \"{}\".", path);
            return EntryType::UNKNOWN;
    }
}

const char* get_entry_type_str(EntryType type)
{
    switch (type) {
        case EntryType::NONEXISTENT:
            return "Nonexistent";
        case EntryType::FILE:
            return "File";
        case EntryType::DIRECTORY:
            return "Directory";
        case EntryType::SYMBOL_LINK:
            return "Symbol link";
        case EntryType::BLOCK_DEVICE:
            return "Block device";
        case EntryType::CHARACTER_DEVICE:
            return "Character Device";
        case EntryType::FIFO:
            return "FIFO";
        case EntryType::SOCKET:
            return "Socket";
        case EntryType::UNKNOWN:
        default:
            return "Unknown";
    }
}

}  // namespace origin::filesystem
