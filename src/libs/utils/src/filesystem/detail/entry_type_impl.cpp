/**
 * @file entry_type_impl.cpp
 * @brief 内部入口类型查询的实现。
 * @details 通过 `std::filesystem::symlink_status` 查询条目的原始类型，不跟随符号链接；
 *          查询失败记录 ERR 日志并透传错误码，标准库无法识别的类型记录 WARN 日志并映射为
 *          `EntryType::Unknown`。
 */

#include "filesystem/detail/entry_type_impl.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/log_format.hpp"

namespace fs = std::filesystem;
namespace origin::filesystem::detail {

ErrorCode get_entry_type(const std::filesystem::path& fs_path,
                         EntryType& out,
                         std::string_view param)
{
    const std::string context =
        param.empty() ? format_path_field("path", fs_path) : std::string(param);
    // symlink_status 不跟随链接，可保留“链接本身”的类型；用 error_code 重载避免抛异常。
    std::error_code ec;
    fs::file_status const status = fs::symlink_status(fs_path, ec);
    if (ec) {
        // 路径中间某段不是目录时（如 "<file>/missing"），symlink_status 返回
        // ENOTDIR/ERROR_DIRECTORY；该路径不可能对应任何目录项，应按“不存在”处理，
        // 与 std::filesystem::exists 的语义及 remove/delete_directory 的幂等行为保持一致。
        if (ec == std::errc::no_such_file_or_directory || ec == std::errc::not_a_directory) {
            out = EntryType::Nonexistent;
            return ERR_COMM_SUCCESS;
        }
        const ErrorCode err_code = to_error_code(ec);

        ORIGIN_DEBUG_ERROR("Get entry type failed: symlink_status failed. {}, {}. {}.",
                           format_error_code_name(err_code),
                           format_system_error_fields(ec),
                           context);
        return err_code;
    }

    EntryType type = EntryType::Unknown;
    switch (status.type()) {
        case fs::file_type::not_found:  // 路径不存在
            type = EntryType::Nonexistent;
            break;
        case fs::file_type::regular:  // 普通文件
            type = EntryType::File;
            break;
        case fs::file_type::directory:  // 目录
            type = EntryType::Directory;
            break;
        case fs::file_type::symlink:  // 符号链接本身（不跟随目标）
            type = EntryType::SymbolLink;
            break;
        case fs::file_type::character:  // 字符设备
            type = EntryType::CharacterDevice;
            break;
        case fs::file_type::block:  // 块设备
            type = EntryType::BlockDevice;
            break;
        case fs::file_type::fifo:  // 命名管道（FIFO）
            type = EntryType::Fifo;
            break;
        case fs::file_type::socket:  // 套接字
            type = EntryType::Socket;
            break;
        case fs::file_type::none:  // 类型未确定
            type = EntryType::None;
            break;
        case fs::file_type::unknown:  // 标准库无法识别的具体类型
        default: {                    // 防御未来新增的枚举值，同样按未知处理
            type = EntryType::Unknown;
            ORIGIN_DEBUG_WARN("Get entry type failed. Entry type invalid. {}, {}.",
                              format_kv_field("type", static_cast<int>(status.type())),
                              context);
            break;
        }
    }
    out = type;
    return ERR_COMM_SUCCESS;
}

}  // namespace origin::filesystem::detail
