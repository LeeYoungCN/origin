/**
 * @file file_writer_impl.cpp
 * @brief file_writer_impl 实现。
 */
#include "filesystem/detail/file_writer_impl.hpp"

#include <algorithm>
#include <cerrno>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include "origin/common/common_error_code.h"
#include "origin/common/constants/filesystem_constants.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/macros/compiler.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"
#include "origin/utils/utils_error_code.h"

#include "filesystem/detail/error_code_conversion.hpp"

#define MODE_STR(mode) ((mode) ? "overwrite" : "append")

namespace {
FileSize text_size(std::string_view str)
{
    FileSize size = str.size();
#if OS_WINDOWS
    size += static_cast<FileSize>(std::count(str.begin(), str.end(), '\n'));
#endif
    return size;
}

[[noreturn]] void throw_file_writer_error(const ErrorCode errc, std::string_view file)
{
    ORIGIN_DEBUG_ERR("Open file failed. file: \"{}\", msg: {}.", file, get_utils_err_msg(errc));

    std::string message = "Failed to open file: \"";
    message.append(file).append("\", msg: ").append(get_utils_err_msg(errc));

    if (errc == ERR_COMM_PARAM_EMPTY || errc == ERR_COMM_PARAM_INVALID ||
        errc == ERR_UTILS_PATH_INVALID) {
        throw std::invalid_argument(message);
    }
    throw std::runtime_error(message);
}
}  // namespace

namespace origin::filesystem::detail {

FileWriterImpl::FileWriterImpl(std::string_view file, bool overwrite) : _file()
{
    if (file.empty()) {
        throw_file_writer_error(ERR_COMM_PARAM_EMPTY, file);
    }

    _errcode = to_absolute_path(file, "", _file);
    if (_errcode != ERR_COMM_SUCCESS) {
        throw_file_writer_error(_errcode, file);
    }

    const EntryType type = get_entry_type(_file);
    if (type != EntryType::FILE && type != EntryType::NONEXISTENT) {
        _errcode = ERR_UTILS_NOT_FILE;
        throw_file_writer_error(_errcode, _file);
    }

    _errcode = create_dir(get_directory(_file));
    if (_errcode != ERR_COMM_SUCCESS) {
        throw_file_writer_error(_errcode, _file);
    }

    _errcode = open_it(overwrite);
    if (_errcode != ERR_COMM_SUCCESS) {
        throw_file_writer_error(_errcode, _file);
    }
}

ErrorCode FileWriterImpl::close_it()
{
    _errcode = ERR_COMM_SUCCESS;
    if (!_stream.is_open()) {
        return _errcode;
    }

    _stream.close();
    if (!_stream.is_open()) {
        _currSize = 0;
    }
    if (_stream.fail()) {
        _errcode = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR("Close file failed. file: \"{}\", msg: {}.",
                         _file.c_str(),
                         get_utils_err_msg(_errcode));
        return _errcode;
    }

    ORIGIN_DEBUG_TRACE("Close file success. file: \"{}\".", _file.data());
    return _errcode;
}

ErrorCode FileWriterImpl::open_it(bool overwrite)
{
    if (overwrite) {
        _mode = (std::ios::out | std::ios::trunc);
    } else {
        _mode = (std::ios::out | std::ios::app);
    }

    _stream = std::ofstream(_file, _mode);

    date_time::sleep_ms(origin::filesystem::FILE_OPEN_INTERVAL_MS);

    if (!_stream.is_open()) {
        std::error_code const ec(errno, std::generic_category());
        _errcode = to_error_code(ec);
        ORIGIN_DEBUG_ERR("Open file failed. file: \"{}\", mode: {}, msg: {}",
                         _file.data(),
                         MODE_STR(overwrite),
                         get_utils_err_msg(_errcode));
        return _errcode;
    }

    FileSize size = 0;
    _errcode = get_file_size(_file, size);
    if (_errcode != ERR_COMM_SUCCESS) {
        return _errcode;
    }
    _currSize = size;

    ORIGIN_DEBUG_TRACE(
        "Open file success. file: \"{}\", mode: {}.", _file.data(), MODE_STR(overwrite));
    _errcode = ERR_COMM_SUCCESS;
    return _errcode;
}

FileSize FileWriterImpl::get_file_size_it()
{
    return get_file_size(_file);
}

ErrorCode FileWriterImpl::reopen(bool overwrite)
{
    (void)close_it();

    // close 失败时旧流状态不可信，丢弃后强制重新关联；close 错误只记录，不阻断恢复。
    _stream = std::ofstream{};
    return open_it(overwrite);
}

ErrorCode FileWriterImpl::close()
{
    return close_it();
}

ErrorCode FileWriterImpl::write_it(std::string_view str)
{
    if (!_stream.is_open()) {
        _errcode = ERR_UTILS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERR(
            "Write failed. file: \"{}\", msg: {}.", _file.c_str(), get_utils_err_msg(_errcode));
        return _errcode;
    }

    _stream.write(str.data(), static_cast<std::streamsize>(str.size()));
    if (_stream.fail()) {
        _errcode = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR(
            "Write failed. file: \"{}\", msg: {}.", _file.c_str(), get_utils_err_msg(_errcode));
        return _errcode;
    }

    _errcode = ERR_COMM_SUCCESS;
    _currSize += text_size(str);
    return _errcode;
}

ErrorCode FileWriterImpl::write(std::string_view str)
{
    return write_it(str);
}

ErrorCode FileWriterImpl::write_line(std::string_view str)
{
    if (write_it(str) != ERR_COMM_SUCCESS) {
        return _errcode;
    }

    _stream.put('\n');
    if (_stream.fail()) {
        _errcode = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR("Write line failed. file: \"{}\", msg: {}.",
                         _file.c_str(),
                         get_utils_err_msg(_errcode));
        return _errcode;
    }

    _errcode = ERR_COMM_SUCCESS;
    _currSize += origin::filesystem::LF_LENGTH;
    return _errcode;
}

ErrorCode FileWriterImpl::flush()
{
    if (!_stream.is_open()) {
        _errcode = ERR_UTILS_FILE_NOT_OPEN;
        ORIGIN_DEBUG_ERR(
            "Flush failed. file: \"{}\", msg: {}.", _file.c_str(), get_utils_err_msg(_errcode));
        return _errcode;
    }

    _stream.flush();
    if (_stream.fail()) {
        _errcode = ERR_UTILS_IO_ERROR;
        ORIGIN_DEBUG_ERR(
            "Flush failed. file: \"{}\", msg: {}.", _file.c_str(), get_utils_err_msg(_errcode));
        return _errcode;
    }

    _errcode = ERR_COMM_SUCCESS;
    _currSize = get_file_size_it();
    return _errcode;
}

FileSize FileWriterImpl::size()
{
    if (_stream.is_open()) {
        return _currSize;
    }
    FileSize size = 0;
    (void)get_file_size(_file, size);
    return size;
}

std::string FileWriterImpl::filename_stem() const
{
    return get_filename_stem(_file);
}

std::string FileWriterImpl::filename() const
{
    return get_filename(_file);
}

std::string FileWriterImpl::directory() const
{
    return get_directory(_file);
}

std::string FileWriterImpl::full_path() const
{
    return _file;
}

std::string FileWriterImpl::extension() const
{
    return get_extension(_file);
}

}  // namespace origin::filesystem::detail
