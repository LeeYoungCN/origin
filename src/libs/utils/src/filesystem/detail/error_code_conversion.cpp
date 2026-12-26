/**
 * @file error_code_conversion.cpp
 * @brief error_code_conversion 实现。
 */
#include "filesystem/detail/error_code_conversion.hpp"

#include "origin/common/error/error_codes.h"
#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// NOLINTNEXTLINE(misc-include-cleaner): SDK 窄头文件的平台宏由 windows.h 建立
#include <windows.h>

#include <minwindef.h>
#include <winbase.h>
#include <winerror.h>
#include <winnt.h>

// NOLINTNEXTLINE(modernize-deprecated-headers): _set_doserrno/_doserrno 为 MSVC CRT 扩展，由
// stdlib.h 提供
#include <stdlib.h>

#include "detail/utf8.hpp"
#endif

#include <cerrno>
#include <exception>
#include <filesystem>
#include <new>
#include <string>
#include <system_error>
#include <unordered_map>

#include "origin/common/debug/debug_logger.hpp"
#include "origin/common/format/kv.hpp"
#include "origin/common/types/error_code_types.h"

namespace {
ErrorCode map_generic_error(const std::error_code& ec)
{
    static const std::unordered_map<int, ErrorCode> err_map = {
        {static_cast<int>(std::errc::permission_denied), ERR_FILESYS_PERMISSION_DENIED},
        {static_cast<int>(std::errc::no_such_file_or_directory), ERR_FILESYS_NOT_FOUND},
        {static_cast<int>(std::errc::file_exists), ERR_FILESYS_ALREADY_EXISTS},
        {static_cast<int>(std::errc::directory_not_empty), ERR_FILESYS_DIR_NOT_EMPTY},
        {static_cast<int>(std::errc::is_a_directory), ERR_FILESYS_IS_A_DIRECTORY},
        {static_cast<int>(std::errc::not_a_directory), ERR_FILESYS_NOT_DIRECTORY},
        {static_cast<int>(std::errc::filename_too_long), ERR_FILESYS_PATH_TOO_LONG},
        {static_cast<int>(std::errc::invalid_argument), ERR_FILESYS_PATH_INVALID},
        {static_cast<int>(std::errc::io_error), ERR_FILESYS_IO_ERROR}};

    auto it = err_map.find(ec.value());
    return (it != err_map.end() ? it->second : ERR_COMM_GENERIC_ERROR);
}

#if OS_WINDOWS
ErrorCode map_system_error(const std::error_code& ec)
{
    static const std::unordered_map<int, ErrorCode> err_map = {
        {ERROR_FILE_NOT_FOUND, ERR_FILESYS_NOT_FOUND},
        {ERROR_PATH_NOT_FOUND, ERR_FILESYS_NOT_FOUND},
        {ERROR_DIR_NOT_EMPTY, ERR_FILESYS_DIR_NOT_EMPTY},
        {ERROR_FILE_EXISTS, ERR_FILESYS_ALREADY_EXISTS},
        {ERROR_ALREADY_EXISTS, ERR_FILESYS_ALREADY_EXISTS},
        {ERROR_SHARING_VIOLATION, ERR_FILESYS_SHARING_VIOLATION},
        {ERROR_ACCESS_DENIED, ERR_FILESYS_PERMISSION_DENIED},
        {ERROR_FILENAME_EXCED_RANGE, ERR_FILESYS_PATH_TOO_LONG},
        {ERROR_INVALID_NAME, ERR_FILESYS_PATH_INVALID},
        {ERROR_BAD_PATHNAME, ERR_FILESYS_PATH_INVALID},
        {ERROR_DIRECTORY, ERR_FILESYS_NOT_DIRECTORY}};

    auto it = err_map.find(ec.value());
    return (it != err_map.end() ? it->second : ERR_COMM_SYSTEM_ERROR);
}

std::string format_win32_message(DWORD code)
{
    LPWSTR buffer = nullptr;
    const DWORD length = ::FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        code,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&buffer),
        0,
        nullptr);
    if (length == 0 || buffer == nullptr) {
        return {};
    }

    std::wstring wide(buffer, length);
    (void)::LocalFree(buffer);
    while (!wide.empty() && (wide.back() == L'\r' || wide.back() == L'\n')) {
        wide.pop_back();
    }

    std::string utf8;
    if (!origin::utf8::wide_to_utf8(wide, utf8)) {
        return {};
    }
    return utf8;
}

std::string error_message_utf8(const std::error_code& ec)
{
    if (ec.category() == std::system_category()) {
        std::string message = format_win32_message(static_cast<DWORD>(ec.value()));
        if (!message.empty()) {
            return message;
        }
        return "<invalid message>";
    }
    return ec.message();
}
#else
std::string error_message_utf8(const std::error_code& ec)
{
    return ec.message();
}
#endif
}  // namespace

namespace origin::filesystem::detail {
ErrorCode to_error_code(const std::exception& ex)
{
    // 必须按动态类型判型。不要用 throw_with_nested(ex)：模板参数取的是 ex 的静态
    // 类型 std::exception，抛出的对象只派生自 std::exception，下面的具体类型分支
    // 永远不会命中，所有异常都会被当成普通 std::exception。
    // filesystem_error 派生自 system_error，必须先判，否则会被下面的 system_error 分支吞掉。
    if (const auto* fse = dynamic_cast<const std::filesystem::filesystem_error*>(&ex)) {
        // 文件系统异常：保留其 error_code 的具体映射；无错误码时按系统错误兜底。
        ORIGIN_DEBUG_WARN("Convert exception. {}, {}, {}, {}.",
                          format_kv_field("message", fse->what()),
                          format_kv_field("type", "std::filesystem::filesystem_error"),
                          format_kv_field("category", fse->code().category().name()),
                          format_kv_field("value", fse->code().value()));
        return fse->code() ? to_error_code(fse->code()) : ERR_COMM_SYSTEM_ERROR;
    }

    if (const auto* se = dynamic_cast<const std::system_error*>(&ex)) {
        // 其他系统异常：同样按 error_code 映射；无错误码时按系统错误兜底。
        ORIGIN_DEBUG_WARN("Convert exception. {}, {}, {}, {}.",
                          format_kv_field("message", se->what()),
                          format_kv_field("type", "std::system_error"),
                          format_kv_field("category", se->code().category().name()),
                          format_kv_field("value", se->code().value()));
        return se->code() ? to_error_code(se->code()) : ERR_COMM_SYSTEM_ERROR;
    }

    if (dynamic_cast<const std::bad_alloc*>(&ex) != nullptr) {
        // 内存分配失败（含派生类 bad_array_new_length），统一映射为分配失败码。
        const bool is_bad_array_new_length =
            dynamic_cast<const std::bad_array_new_length*>(&ex) != nullptr;
        ORIGIN_DEBUG_ERROR(
            "Convert exception. {}, {}.",
            format_kv_field("message", ex.what()),
            format_kv_field(
                "type", is_bad_array_new_length ? "std::bad_array_new_length" : "std::bad_alloc"));
        return ERR_COMM_MALLOC_FAILED;
    }

    // 未识别的 std::exception 类型：无法映射到具体错误码，转换失败，回退通用错误。
    ORIGIN_DEBUG_ERROR("Convert exception failed. Unknown exception. {}.",
                       format_kv_field("message", ex.what()));
    return ERR_COMM_GENERIC_ERROR;
}

ErrorCode to_error_code(const std::error_code& ec)
{
    if (!ec) {
        return ERR_COMM_SUCCESS;
    }
    // 转换前输出 WARN 记录原始错误码，便于默认 INFO 级别下看到具体失败原因；
    // 具体失败由调用层继续上报。
    ORIGIN_DEBUG_WARN("Convert std::error_code. {}, {}, {}.",
                      format_kv_field("message", error_message_utf8(ec)),
                      format_kv_field("category", ec.category().name()),
                      format_kv_field("value", ec.value()));

    if (ec.category() == std::system_category()) {
#if OS_WINDOWS
        return map_system_error(ec);
#else
        // POSIX 的 system_category 也是 errno，复用 generic 映射；
        // 未命中时仍回退 ERR_COMM_SYSTEM_ERROR。
        return map_generic_error(ec);
#endif
    }

    if (ec.category() == std::generic_category()) {
        return map_generic_error(ec);
    }

    // 自定义 error_category 是合法输入；FATAL 在 Debug 下会 abort，不能用在这里。
    ORIGIN_DEBUG_ERROR("Convert error code. {}, {}.",
                       format_kv_field("message", "Unknown error category"),
                       format_kv_field("category", ec.category().name()));
    return ERR_COMM_UNKNOWN_ERROR;
}

void reset_io_errno() noexcept
{
    errno = 0;
#if OS_WINDOWS
    // 与 errno 一起清零，避免读到上一次残留的 Win32 错误码。
    (void)_set_doserrno(0);
#endif
}

ErrorCode to_error_code_from_io_error(int err)
{
#if OS_WINDOWS
    // CRT 的 _doserrno 保留底层 Win32 错误码，比 errno 更具体（如共享冲突）。
    // 直接读宏：MSVC 与 MinGW 的 _get_doserrno 参数类型不一致（int* 与 unsigned long*）。
    // NOLINTNEXTLINE(misc-include-cleaner): _doserrno 是 MSVC CRT 在 stdlib.h
    // 中定义的宏，clang-tidy 无法识别其来源
    const int dos_err = static_cast<int>(_doserrno);
    if (dos_err != 0) {
        const ErrorCode code = to_error_code(std::error_code(dos_err, std::system_category()));
        // 命中 Win32 具体错误时优先采用；未命中（SYSTEM_ERROR）再回退 errno。
        if (code != ERR_COMM_SYSTEM_ERROR) {
            return code;
        }
    }
#endif

    if (err == 0) {
        return ERR_FILESYS_IO_ERROR;
    }

    const ErrorCode code = to_error_code(std::error_code(err, std::generic_category()));
    return code == ERR_COMM_SUCCESS ? ERR_FILESYS_IO_ERROR : code;
}

}  // namespace origin::filesystem::detail
