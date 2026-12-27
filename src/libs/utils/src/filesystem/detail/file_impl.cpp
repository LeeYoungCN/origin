/**
 * @file file_impl.cpp
 * @brief 内部文件操作的实现。
 */
#include "filesystem/detail/file_impl.hpp"

#include <cerrno>
#include <cstdint>
#include <filesystem>
#include <format>
#include <limits>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/log_format.hpp"
#include "filesystem/detail/native/file_handle.hpp"
#include "filesystem/detail/native/file_platform.hpp"

namespace fs = std::filesystem;

namespace origin::filesystem::detail {

ErrorCode check_source_file(const std::filesystem::path& fs_path,
                            std::string_view operation,
                            std::string_view context)
{
    EntryType type = EntryType::Unknown;
    if (const ErrorCode err_code = get_entry_type(fs_path, type, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    if (type == EntryType::Nonexistent) {
        ORIGIN_DEBUG_ERROR("{} failed: source not found. {}. {}.",
                           operation,
                           format_error_code_name(ERR_FILESYS_NOT_FOUND),
                           context);
        return ERR_FILESYS_NOT_FOUND;
    }

    if (type != EntryType::File) {
        ORIGIN_DEBUG_ERROR("{} failed: source is not a file. {}. {}, {}.",
                           operation,
                           format_error_code_name(ERR_FILESYS_NOT_FILE),
                           format_kv_field("type", get_entry_type_name(type)),
                           context);
        return ERR_FILESYS_NOT_FILE;
    }

    return ERR_COMM_SUCCESS;
}

namespace {
ErrorCode check_destination_file(const std::filesystem::path& path,
                                 bool overwrite,
                                 std::string_view operation,
                                 std::string_view context)
{
    EntryType type = EntryType::Unknown;
    if (const ErrorCode err_code = get_entry_type(path, type, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    if (type == EntryType::Nonexistent) {
        return ERR_COMM_SUCCESS;
    }

    if (type != EntryType::File) {
        ORIGIN_DEBUG_ERROR("{} failed: destination is not a file. {}. {}, {}.",
                           operation,
                           format_error_code_name(ERR_FILESYS_NOT_FILE),
                           format_kv_field("type", get_entry_type_name(type)),
                           context);
        return ERR_FILESYS_NOT_FILE;
    }
    if (!overwrite) {
        ORIGIN_DEBUG_ERROR("{} failed: destination already exists. {}. {}.",
                           operation,
                           format_error_code_name(ERR_FILESYS_ALREADY_EXISTS),
                           context);
        return ERR_FILESYS_ALREADY_EXISTS;
    }

    return ERR_COMM_SUCCESS;
}

ErrorCode check_src_dest(const std::filesystem::path& fs_src,
                         const std::filesystem::path& fs_dest,
                         bool overwrite,
                         std::string_view operation,
                         std::string_view context)
{
    if (const ErrorCode err_code = check_source_file(fs_src, operation, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    return check_destination_file(fs_dest, overwrite, operation, context);
}

std::string format_src_dest_context(const std::filesystem::path& fs_src,
                                    const std::filesystem::path& fs_dest,
                                    bool overwrite)
{
    return std::format("{}, {}, {}",
                       format_path_field("src", fs_src),
                       format_path_field("dest", fs_dest),
                       format_kv_field("overwrite", overwrite));
}

// 查询原生文件大小，调用方负责先确认路径是普通文件。
ErrorCode query_file_size(const std::filesystem::path& fs_path,
                          FileSize& out,
                          std::string_view context)
{
    constexpr std::string_view kOperation = "Get file size";
    std::error_code ec;
    const std::uintmax_t raw_size = fs::file_size(fs_path, ec);
    const ErrorCode err_code = to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: file_size failed. {}, {}. {}.",
                           kOperation,
                           format_error_code_name(err_code),
                           format_system_error_fields(ec),
                           context);
        return err_code;
    }
    if (raw_size > std::numeric_limits<FileSize>::max()) {
        ORIGIN_DEBUG_ERROR("{} failed: file size exceeds FileSize range. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_IO_ERROR),
                           format_kv_field("raw_size", raw_size),
                           context);
        return ERR_FILESYS_IO_ERROR;
    }

    out = static_cast<FileSize>(raw_size);
    return ERR_COMM_SUCCESS;
}

// 查询原生文件最后修改时间，调用方负责先确认路径是普通文件。
ErrorCode query_file_modify_time(const std::filesystem::path& fs_path,
                                 TimestampMs& out,
                                 std::string_view context)
{
    constexpr std::string_view kOperation = "Get file modify time";
    const ErrorCode err_code = get_file_modify_time_native(fs_path, out);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: native query failed. {}. {}.",
                           kOperation,
                           format_error_code_name(err_code),
                           context);
        return err_code;
    }
    return ERR_COMM_SUCCESS;
}
}  // namespace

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
        ORIGIN_DEBUG_ERROR("{} failed: target is not a file. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_NOT_FILE),
                           format_kv_field("type", get_entry_type_name(type)),
                           context);
        return ERR_FILESYS_NOT_FILE;
    }

    reset_io_errno();
    FileHandle file = open_file(fs_path, "ab");
    const int open_errno = errno;
    if (file) {
        ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, context);
        return ERR_COMM_SUCCESS;
    }
    const ErrorCode err_code = to_error_code_from_io_error(open_errno);
    ORIGIN_DEBUG_ERROR("{} failed: open failed. {}, {}. {}.",
                       kOperation,
                       format_error_code_name(err_code),
                       format_io_error_fields(open_errno),
                       context);
    return err_code;
}

ErrorCode delete_file(const std::filesystem::path& fs_path, std::string_view param)
{
    constexpr std::string_view kOperation = "Delete file";
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);
    EntryType type = EntryType::Unknown;
    if (const ErrorCode status_code = get_entry_type(fs_path, type, context);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::Nonexistent) {
        // 删除不存在的文件视为成功（幂等）。
        ORIGIN_DEBUG_TRACE("{} succeeded. File not found. {}.", kOperation, context);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::File) {
        ORIGIN_DEBUG_ERROR("{} failed: target is not a file. {}. {}, {}.",
                           kOperation,
                           format_error_code_name(ERR_FILESYS_NOT_FILE),
                           format_kv_field("type", get_entry_type_name(type)),
                           context);
        return ERR_FILESYS_NOT_FILE;
    }

    std::error_code ec;
    std::filesystem::remove(fs_path, ec);

    const ErrorCode err_code = to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: remove failed. {}, {}. {}.",
                           kOperation,
                           format_error_code_name(err_code),
                           format_system_error_fields(ec),
                           context);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, context);

    return ERR_COMM_SUCCESS;
}

ErrorCode copy_file(const std::filesystem::path& fs_src,
                    const std::filesystem::path& fs_dest,
                    bool overwrite,
                    std::string_view param)
{
    constexpr std::string_view kOperation = "Copy file";
    const std::string context =
        param.empty() ? format_src_dest_context(fs_src, fs_dest, overwrite) : std::string(param);

    if (const ErrorCode err_code = check_src_dest(fs_src, fs_dest, overwrite, kOperation, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    const fs::copy_options option =
        (overwrite ? fs::copy_options::overwrite_existing : fs::copy_options::none);

    std::error_code ec;
    fs::copy_file(fs_src, fs_dest, option, ec);
    const ErrorCode err_code = to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: copy_file failed. {}, {}. {}.",
                           kOperation,
                           format_error_code_name(err_code),
                           format_system_error_fields(ec),
                           context);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, context);
    return ERR_COMM_SUCCESS;
}

ErrorCode rename_file(const std::filesystem::path& fs_src,
                      const std::filesystem::path& fs_dest,
                      bool overwrite,
                      std::string_view param)
{
    constexpr std::string_view kOperation = "Rename file";
    const std::string context =
        param.empty() ? format_src_dest_context(fs_src, fs_dest, overwrite) : std::string(param);

    if (const ErrorCode err_code = check_src_dest(fs_src, fs_dest, overwrite, kOperation, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    std::error_code ec;
    fs::rename(fs_src, fs_dest, ec);
    const ErrorCode err_code = to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERROR("{} failed: rename failed. {}, {}. {}.",
                           kOperation,
                           format_error_code_name(err_code),
                           format_system_error_fields(ec),
                           context);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} succeeded. {}.", kOperation, context);
    return ERR_COMM_SUCCESS;
}

ErrorCode get_file_size(const std::filesystem::path& fs_path, FileSize& out, std::string_view param)
{
    constexpr std::string_view kOperation = "Get file size";
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);

    if (const ErrorCode err_code = check_source_file(fs_path, kOperation, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    return query_file_size(fs_path, out, context);
}

ErrorCode get_file_modify_time(const std::filesystem::path& fs_path,
                               TimestampMs& out,
                               std::string_view param)
{
    constexpr std::string_view kOperation = "Get file modify time";
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);

    if (const ErrorCode err_code = check_source_file(fs_path, kOperation, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    return query_file_modify_time(fs_path, out, context);
}

ErrorCode get_file_info(const std::filesystem::path& fs_path, FileInfo& out, std::string_view param)
{
    constexpr std::string_view kOperation = "Get file info";
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);

    if (const ErrorCode err_code = check_source_file(fs_path, kOperation, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    FileInfo file_info{};
    file_info.type = EntryType::File;
    if (const ErrorCode err_code = query_file_size(fs_path, file_info.size, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    if (const ErrorCode err_code = query_file_modify_time(fs_path, file_info.modify_time, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    out = std::move(file_info);
    return ERR_COMM_SUCCESS;
}

}  // namespace origin::filesystem::detail
