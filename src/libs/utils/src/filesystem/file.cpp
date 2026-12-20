/**
 * @file file.cpp
 * @brief 文件操作实现。
 */

#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// NOLINTNEXTLINE(misc-include-cleaner): SDK 窄头文件的平台宏由 windows.h 建立
#include <windows.h>

#include <errhandlingapi.h>
#include <fileapi.h>
#include <minwinbase.h>
#include <minwindef.h>
#include <stringapiset.h>
#include <winnls.h>
#include <winnt.h>

#include "origin/common/constants/date_time_constants.h"
#else
#include <chrono>
#include <exception>
#endif

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <limits>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "filesystem/detail/entry_type.hpp"
#include "filesystem/detail/error_code_conversion.hpp"
#include "filesystem/detail/path_encoding.hpp"

// std::ios::out：默认模式，创建文件（若存在则截断）。
// std::ios::app：追加模式（文件存在时在末尾添加内容，不截断）。
// std::ios::binary：二进制模式（避免文本模式的换行符转换）。
// std::ios::trunc 表示如果文件存在则截断它（覆盖原有内容）

namespace {
namespace fs = std::filesystem;
using namespace origin::filesystem;
#if OS_WINDOWS
using namespace origin::date_time;
#endif  // OS_WINDOWS

ErrorCode check_existing_file(const std::filesystem::path& path,
                              std::string_view operation,
                              std::string_view param)
{
    EntryType type = EntryType::UNKNOWN;
    const ErrorCode status_code = detail::get_entry_type(path, type);
    if (status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::NONEXISTENT) {
        ORIGIN_DEBUG_ERR("{} failed. file not found. {}.", operation, param);
        return ERR_UTILS_NOT_FOUND;
    }

    if (type != EntryType::FILE) {
        ORIGIN_DEBUG_ERR(
            "{} failed. file invalid. type: {}. {}.", operation, get_entry_type_name(type), param);
        return ERR_UTILS_NOT_FILE;
    }

    return ERR_COMM_SUCCESS;
}

ErrorCode check_destination_file(const std::filesystem::path& path,
                                 bool overwrite,
                                 std::string_view operation,
                                 std::string_view param)
{
    EntryType type = EntryType::UNKNOWN;
    const ErrorCode status_code = detail::get_entry_type(path, type);
    if (status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }

    if (type == EntryType::NONEXISTENT) {
        return ERR_COMM_SUCCESS;
    }

    if (type != EntryType::FILE) {
        ORIGIN_DEBUG_ERR(
            "{} failed. dest invalid. type: {}. {}.", operation, get_entry_type_name(type), param);
        return ERR_UTILS_NOT_FILE;
    }
    if (!overwrite) {
        ORIGIN_DEBUG_ERR("{} failed. dest already exist. {}.", operation, param);
        return ERR_UTILS_ALREADY_EXISTS;
    }

    return ERR_COMM_SUCCESS;
}

ErrorCode map_io_errno(int err)
{
    const std::error_code ec(err, std::generic_category());
    const ErrorCode code = detail::to_error_code(ec);
    // to_error_code 对 errno == 0 返回成功；流失败不能据此返回成功。
    return code == ERR_COMM_SUCCESS ? ERR_UTILS_IO_ERROR : code;
}

// write_text_file 与 write_binary_file 的公共流程。
ErrorCode write_file_impl(std::string_view path,
                          std::string_view content,
                          bool overwrite,
                          bool binary)
{
    const std::string_view operation = binary ? "Write binary file" : "Write text file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    std::string param = std::format(R"(file: "{}", overwrite: {})", path, overwrite);
    EntryType type = EntryType::UNKNOWN;
    if (const ErrorCode status_code = detail::get_entry_type(fs_path, type);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type != EntryType::NONEXISTENT && type != EntryType::FILE) {
        ORIGIN_DEBUG_ERR(
            "{} failed. file invalid. type: {}. {}.", operation, get_entry_type_name(type), param);
        return ERR_UTILS_NOT_FILE;
    }

    std::ios::openmode mode = std::ios::out;
    if (binary) {
        mode |= std::ios::binary;
    }
    if (overwrite) {
        mode |= std::ios::trunc;
    } else {
        mode |= std::ios::app;
    }
    errno = 0;
    std::ofstream file(fs_path, mode);
    const int open_errno = errno;
    if (!file.is_open()) {
        const ErrorCode code = map_io_errno(open_errno);
        ORIGIN_DEBUG_ERR("{} failed to open. {}. {}.", operation, get_utils_err_msg(code), param);
        return code;
    }

    if (!content.empty()) {
        errno = 0;
        file.write(content.data(), static_cast<std::streamsize>(content.size()));
        const int write_errno = errno;
        if (file.fail()) {
            const ErrorCode code = map_io_errno(write_errno);
            ORIGIN_DEBUG_ERR(
                "{} failed while writing. {}. {}.", operation, get_utils_err_msg(code), param);
            return code;
        }
    }

    errno = 0;
    file.close();
    const int close_errno = errno;
    if (file.fail()) {
        const ErrorCode code = map_io_errno(close_errno);
        ORIGIN_DEBUG_ERR(
            "{} failed while closing. {}. {}.", operation, get_utils_err_msg(code), param);
        return code;
    }

    return ERR_COMM_SUCCESS;
}

void append_read_data(std::string& content, const char* data, std::size_t count)
{
    content.append(data, count);
}

void append_read_data(std::vector<uint8_t>& content, const char* data, std::size_t count)
{
    const auto* begin = reinterpret_cast<const uint8_t*>(data);
    content.insert(content.end(), begin, begin + count);
}

// read_text_file 与 read_binary_file 的公共流程。
template <typename Container>
ErrorCode read_file_impl(std::string_view path,
                         Container& out,
                         std::ios::openmode mode,
                         std::string_view operation)
{
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    std::string param = std::format(R"(file: "{}")", path);
    ErrorCode err_code = check_existing_file(fs_path, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    errno = 0;
    std::ifstream file(fs_path, mode);
    const int open_errno = errno;
    if (!file.is_open()) {
        const ErrorCode code = map_io_errno(open_errno);
        ORIGIN_DEBUG_ERR("{} failed. {}. {}.", operation, get_utils_err_msg(code), param);
        return code;
    }

    // 分块读取，结束后检查流状态；成功后才写入 out，失败时保持原值。
    Container content;
    char buffer[4096];
    while (file) {
        file.read(buffer, sizeof(buffer));
        const auto count = file.gcount();
        if (count > 0) {
            append_read_data(content, buffer, static_cast<std::size_t>(count));
        }
    }
    if (file.bad() || !file.eof()) {
        err_code = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR("{} failed. {}. {}.", operation, get_utils_err_msg(err_code), param);
        return err_code;
    }

    out = std::move(content);
    return ERR_COMM_SUCCESS;
}
}  // namespace

namespace origin::filesystem {

namespace fs = std::filesystem;

ErrorCode is_file(std::string_view path, bool& out)
{
    std::string_view operation = "Is file";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }
    EntryType type = EntryType::UNKNOWN;
    if (const ErrorCode err_code = detail::get_entry_type(fs_path, type);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    out = type == EntryType::FILE;
    return ERR_COMM_SUCCESS;
}

bool is_file(std::string_view path)
{
    bool out = false;
    (void)is_file(path, out);
    return out;
}

ErrorCode create_file(std::string_view path)
{
    std::string_view operation = "Create file";

    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }
    std::string param = std::format(R"(file: "{}")", path);
    EntryType type = EntryType::UNKNOWN;
    if (const ErrorCode status_code = detail::get_entry_type(fs_path, type);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::FILE) {
        ORIGIN_DEBUG_TRACE("{} success. File already exist. {}.", operation, param);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::NONEXISTENT) {
        ORIGIN_DEBUG_ERR("{} failed. {}. type: {}, {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_NOT_FILE),
                         get_entry_type_name(type),
                         param);
        return ERR_UTILS_NOT_FILE;
    }

    std::ofstream file(fs_path, std::ios::app | std::ios::binary);
    if (file.is_open()) {
        return ERR_COMM_SUCCESS;
    }
    std::error_code const ec(errno, std::generic_category());
    const ErrorCode code = detail::to_error_code(ec);
    ORIGIN_DEBUG_ERR("{} failed. {}. {}.", operation, get_utils_err_msg(code), param);
    return code;
}

ErrorCode delete_file(std::string_view path)
{
    std::string_view operation = "Delete file";

    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    std::string param = std::format(R"(file: "{}")", path);
    EntryType type = EntryType::UNKNOWN;
    if (const ErrorCode status_code = detail::get_entry_type(fs_path, type);
        status_code != ERR_COMM_SUCCESS) {
        return status_code;
    }
    if (type == EntryType::NONEXISTENT) {
        // 删除不存在的文件视为成功（幂等）。
        ORIGIN_DEBUG_TRACE("{} success. {}.", operation, param);
        return ERR_COMM_SUCCESS;
    }
    if (type != EntryType::FILE) {
        ORIGIN_DEBUG_ERR(
            "{} failed. {}. {}.", operation, get_utils_err_msg(ERR_UTILS_NOT_FILE), param);
        return ERR_UTILS_NOT_FILE;
    }

    std::error_code ec;
    fs::remove(fs_path, ec);

    if (ErrorCode err_code = detail::to_error_code(ec); err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("{} failed. {}. {}.", operation, get_utils_err_msg(err_code), param);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} success. {}", operation, param);

    return ERR_COMM_SUCCESS;
}

ErrorCode copy_file(std::string_view src, std::string_view dest, bool overwrite)
{
    std::string_view operation = "Copy file";

    fs::path fs_src;
    fs::path fs_dest;
    if (!detail::utf8_to_path(src, fs_src) || !detail::utf8_to_path(dest, fs_dest)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. src size: {}, dest size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         src.size(),
                         dest.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    std::string param =
        std::format(R"(src: "{}", dest: "{}", overwrite: {})", src, dest, overwrite);

    ErrorCode err_code = check_existing_file(fs_src, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    err_code = check_destination_file(fs_dest, overwrite, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    fs::copy_options const option =
        (overwrite ? fs::copy_options::overwrite_existing : fs::copy_options::none);

    std::error_code ec;
    fs::copy_file(fs_src, fs_dest, option, ec);
    err_code = detail::to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("{} failed. {}. {}.", operation, get_utils_err_msg(err_code), param);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} success. {}.", operation, param);
    return ERR_COMM_SUCCESS;
}

ErrorCode rename_file(std::string_view src, std::string_view dest, bool overwrite)
{
    std::string_view operation = "Rename file";

    fs::path fs_src;
    fs::path fs_dest;
    if (!detail::utf8_to_path(src, fs_src) || !detail::utf8_to_path(dest, fs_dest)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. src size: {}, dest size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         src.size(),
                         dest.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    std::string param =
        std::format(R"(src: "{}", dest: "{}", overwrite: {})", src, dest, overwrite);

    ErrorCode err_code = check_existing_file(fs_src, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    err_code = check_destination_file(fs_dest, overwrite, operation, param);
    if (err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }

    std::error_code ec;
    fs::rename(fs_src, fs_dest, ec);
    err_code = detail::to_error_code(ec);
    if (err_code != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("{} failed. {}. {}.", operation, get_utils_err_msg(err_code), param);
        return err_code;
    }
    ORIGIN_DEBUG_TRACE("{} success. {}.", operation, param);
    return ERR_COMM_SUCCESS;
}

ErrorCode read_text_file(std::string_view path, std::string& out)
{
    return read_file_impl(path, out, std::ios::in, "Read text file");
}

std::string read_text_file(std::string_view path)
{
    std::string out;
    (void)read_text_file(path, out);
    return out;
}

ErrorCode read_binary_file(std::string_view path, std::vector<uint8_t>& out)
{
    // 二进制模式读取，避免 Windows 文本模式处理 0x1A 与 CRLF。
    return read_file_impl(path, out, std::ios::in | std::ios::binary, "Read binary file");
}

std::vector<uint8_t> read_binary_file(std::string_view path)
{
    std::vector<uint8_t> out;
    (void)read_binary_file(path, out);
    return out;
}

ErrorCode write_text_file(std::string_view path, std::string_view content, bool overwrite)
{
    return write_file_impl(path, content, overwrite, false);
}

ErrorCode write_binary_file(std::string_view path, std::string_view content, bool overwrite)
{
    return write_file_impl(path, content, overwrite, true);
}

ErrorCode get_file_size(std::string_view path, FileSize& out)
{
    const std::string_view operation = "Get file size";
    fs::path fs_path;
    if (!detail::utf8_to_path(path, fs_path)) {
        ORIGIN_DEBUG_ERR("{} failed. {}. path size: {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_PATH_UTF8_INVALID),
                         path.size());
        return ERR_UTILS_PATH_UTF8_INVALID;
    }

    std::string param = std::format(R"(file: "{}")", path);
    const ErrorCode file_code = check_existing_file(fs_path, operation, param);
    if (file_code != ERR_COMM_SUCCESS) {
        return file_code;
    }

    std::error_code ec;
    const std::uintmax_t raw_size = fs::file_size(fs_path, ec);
    if (ec) {
        const ErrorCode code = detail::to_error_code(ec);
        ORIGIN_DEBUG_ERR("{} failed. {}. {}.", operation, get_utils_err_msg(code), param);
        return code;
    }

    if (raw_size > static_cast<std::uintmax_t>(std::numeric_limits<FileSize>::max())) {
        ORIGIN_DEBUG_ERR("{} failed. {}. file size out of range. {}.",
                         operation,
                         get_utils_err_msg(ERR_UTILS_IO_ERROR),
                         param);
        return ERR_UTILS_IO_ERROR;
    }

    out = static_cast<FileSize>(raw_size);
    return ERR_COMM_SUCCESS;
}

FileSize get_file_size(std::string_view path)
{
    FileSize out = 0;
    (void)get_file_size(path, out);
    return out;
}

ErrorCode get_file_modify_time(std::string_view path, TimestampMs& out)
{
#if OS_WINDOWS
    WIN32_FILE_ATTRIBUTE_DATA fileAttr{};
    // convert utf-8 path to wide string for Windows API
    std::wstring wpath;
    if (!path.empty()) {
        const int sz = MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, path.data(), static_cast<int>(path.size()), nullptr, 0);
        if (sz <= 0) {
            ORIGIN_DEBUG_ERR("Get file modify time failed: invalid UTF-8 path.");
            return ERR_UTILS_PATH_INVALID;
        }
        wpath.resize(static_cast<size_t>(sz));
        if (MultiByteToWideChar(CP_UTF8,
                                MB_ERR_INVALID_CHARS,
                                path.data(),
                                static_cast<int>(path.size()),
                                wpath.data(),
                                sz) <= 0) {
            ORIGIN_DEBUG_ERR("Get file modify time failed: UTF-8 to UTF-16 conversion failed.");
            return ERR_UTILS_PATH_INVALID;
        }
    }
    BOOL ok = GetFileAttributesExW(wpath.c_str(), GetFileExInfoStandard, &fileAttr);
    if (!ok) {
        const ErrorCode code = detail::to_error_code(
            std::error_code(static_cast<int>(GetLastError()), std::system_category()));
        ORIGIN_DEBUG_ERR("Get file modify time failed. file: \"{}\", msg: \"{}\".",
                         path,
                         get_utils_err_msg(code));
        return code;
    }

    FILETIME ftLastWrite = fileAttr.ftLastWriteTime;
    ULARGE_INTEGER ul;
    ul.LowPart = ftLastWrite.dwLowDateTime;
    ul.HighPart = ftLastWrite.dwHighDateTime;

    // FILETIME基准：1601-01-01 单位100ns
    // 转毫秒，再减去1601到1970的毫秒差值 11644473600000
    int64_t totalMs = static_cast<int64_t>(ul.QuadPart) / HUNDRED_NANOSECONDS_PER_MILLISECOND;
    out = totalMs - WINDOWS_EPOCH_TO_UNIX_EPOCH_MS;
    return ERR_COMM_SUCCESS;
#else
    try {
        fs::file_time_type const fileTime = fs::last_write_time(path);
        auto sysTime = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            fileTime - std::filesystem::file_time_type::clock::now() +
            std::chrono::system_clock::now());
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(sysTime.time_since_epoch());
        out = static_cast<TimestampMs>(ms.count());
        return ERR_COMM_SUCCESS;
    } catch (const fs::filesystem_error& e) {
        const ErrorCode code = detail::to_error_code(e.code());
        ORIGIN_DEBUG_ERR("Get file modify time failed. file: \"{}\", msg: \"{}\".",
                         path,
                         get_utils_err_msg(code));
        return code;
    } catch (const std::exception& e) {
        const ErrorCode code = detail::to_error_code(e);
        ORIGIN_DEBUG_ERR("Get file modify time failed. file: \"{}\", msg: \"{}\".",
                         path,
                         get_utils_err_msg(code));
        return code;
    }
#endif
}

ErrorCode get_file_info(std::string_view path, FileInfo& out)
{
    FileInfo fileInfo{};
    fileInfo.path = path;
    const EntryType type = get_entry_type(path);
    fileInfo.type = type;

    if (type == EntryType::NONEXISTENT) {
        out = fileInfo;
        return ERR_UTILS_NOT_FOUND;
    }
    if (fileInfo.type == EntryType::FILE) {
        std::error_code ec;
        fileInfo.size = fs::file_size(path, ec);
        if (ec) {
            const ErrorCode code = detail::to_error_code(ec);
            out = fileInfo;
            return code;
        }
    }

    TimestampMs modifyTime = 0;
    const ErrorCode rc = get_file_modify_time(path, modifyTime);
    if (rc != ERR_COMM_SUCCESS) {
        out = fileInfo;
        return rc;
    }
    fileInfo.modifyTime = modifyTime;

    out = fileInfo;
    return ERR_COMM_SUCCESS;
}

// ------------------------------ 值返回便捷重载 ------------------------------

TimestampMs get_file_modify_time(std::string_view path)
{
    TimestampMs out = 0;
    (void)get_file_modify_time(path, out);
    return out;
}

FileInfo get_file_info(std::string_view path)
{
    FileInfo out{};
    (void)get_file_info(path, out);
    return out;
}

}  // namespace origin::filesystem
