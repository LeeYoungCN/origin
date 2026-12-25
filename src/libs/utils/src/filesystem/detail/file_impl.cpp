/**
 * @file file_impl.cpp
 * @brief 内部文件操作的实现。
 */
#include "filesystem/detail/file_impl.hpp"

#include <cerrno>
#include <filesystem>
#include <string>
#include <string_view>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/log_format.hpp"
#include "filesystem/detail/native/file_handle.hpp"

namespace origin::filesystem::detail {

ErrorCode is_file(const std::filesystem::path& fs_path, bool& out, std::string_view param)
{
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);
    EntryType type = EntryType::Unknown;
    if (const ErrorCode err_code = get_entry_type(fs_path, type, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    out = type == EntryType::File;
    return ERR_COMM_SUCCESS;
}

ErrorCode create_file(const std::filesystem::path& fs_path, std::string_view param)
{
    constexpr std::string_view kOperation = "Create file";
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);
    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = get_entry_type(fs_path, type, context);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::File) {
        ORIGIN_DEBUG_TRACE("{} succeeded. File already exists. {}.", kOperation, context);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::Nonexistent) {
        ORIGIN_DEBUG_ERROR("{} failed. {}, {}. {}.",
                           kOperation,
                           format_error_code(ERR_FILESYS_NOT_FILE),
                           format_log_field("type", get_entry_type_name(type)),
                           context);
        return ERR_FILESYS_NOT_FILE;
    }

    reset_io_errno();
    FileHandle file = open_file(fs_path, "ab");
    const int open_errno = errno;
    if (file) {
        ORIGIN_DEBUG_TRACE("{} succeeded. {}", kOperation, context);
        return ERR_COMM_SUCCESS;
    }
    const ErrorCode code = to_error_code_from_io_error(open_errno);
    ORIGIN_DEBUG_ERROR("{} failed. {}. {}.", kOperation, format_error_code(code), context);
    return code;
}
}  // namespace origin::filesystem::detail
