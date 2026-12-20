/**
 * @file entry_type.cpp
 * @brief 文件系统入口实现。
 */

#include "filesystem/detail/entry_type.hpp"

#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <system_error>

#include "origin/common/common_error_code.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/path_encoding.hpp"

namespace fs = std::filesystem;
namespace origin::filesystem::detail {

ErrorCode get_entry_type(const std::filesystem::path& path, EntryType& out)
{
    out = EntryType::UNKNOWN;
    // symlink_status 不跟随链接，可保留“链接本身”的类型；用 error_code 重载避免抛异常。
    std::error_code ec;
    fs::file_status const status = fs::symlink_status(path, ec);
    if (ec) {
        // 路径中间某段不是目录时（如 "<file>/missing"），symlink_status 返回
        // ENOTDIR/ERROR_DIRECTORY；该路径不可能对应任何目录项，应按“不存在”处理，
        // 与 std::filesystem::exists 的语义及 remove/delete_directory 的幂等行为保持一致。
        if (ec == std::errc::no_such_file_or_directory || ec == std::errc::not_a_directory) {
            out = EntryType::NONEXISTENT;
            return ERR_COMM_SUCCESS;
        }
        const ErrorCode err_code = detail::to_error_code(ec);
        // 错误分支通常不会进入，且一次调用只会进入一个；这里才临时把原生路径转成
        // UTF-8 用于诊断，避免正常路径上多一次宽窄转换。
        std::string path_text;
        if (!path_to_utf8(path, path_text)) {
            path_text = "<path encoding failed>";
        }
        ORIGIN_DEBUG_ERR(
            "Get entry type failed. {}. path: \"{}\".", get_utils_err_msg(err_code), path_text);
        return err_code;
    }

    switch (status.type()) {
        case fs::file_type::not_found:
            out = EntryType::NONEXISTENT;
            break;
        case fs::file_type::regular:  // 普通文件
            out = EntryType::FILE;
            break;
        case fs::file_type::directory:
            out = EntryType::DIRECTORY;
            break;
        case fs::file_type::symlink:
            out = EntryType::SYMBOL_LINK;
            break;
        case fs::file_type::character:  // 字符设备
            out = EntryType::CHARACTER_DEVICE;
            break;
        case fs::file_type::block:
            out = EntryType::BLOCK_DEVICE;
            break;
        case fs::file_type::fifo:
            out = EntryType::FIFO;
            break;
        case fs::file_type::socket:
            out = EntryType::SOCKET;
            break;
        case fs::file_type::none:
        case fs::file_type::unknown:
        default:
            break;
    }
    return ERR_COMM_SUCCESS;
}

}  // namespace origin::filesystem::detail

namespace origin::filesystem {

ErrorCode get_entry_type(std::string_view path, EntryType& out)
{
    std::string_view operation = "Get entry type";
    fs::path p;
    if (!detail::utf8_to_path(path, p)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    std::string param = std::format(R"( path: "{}")", path);
    // 内部查询失败时已在错误分支临时转换路径并记录日志，这里保持 out 不变并透传错误码。
    EntryType type = EntryType::UNKNOWN;
    const ErrorCode err_code = detail::get_entry_type(p, type);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("{} failed. {}. {}.", operation, get_utils_err_msg(err_code), param);
        return err_code;
    }
    if (type == EntryType::UNKNOWN) {
        ORIGIN_DEBUG_WARN("{} failed. Unknown entry type. {}.", operation, param);
    }
    out = type;
    return ERR_COMM_SUCCESS;
}

EntryType get_entry_type(std::string_view path)
{
    EntryType type = EntryType::UNKNOWN;
    (void)get_entry_type(path, type);
    return type;
}

}  // namespace origin::filesystem
