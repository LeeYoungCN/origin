/**
 * @file error_message.cpp
 * @brief 错误码名称、文案与格式化查询实现。
 */
#include "origin/common/error/error_message.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <iterator>
#include <string>

#include "origin/common/error/error_codes.h"
#include "origin/common/types/error_code_types.h"

namespace {

struct ErrorCodeEntry {
    ErrorCode code;
    const char* name;
    const char* message;
};

// code 既是表项的数值来源，也用 #code 自动生成稳定符号名；message 仍手写。
#define MAKE_ERROR_CODE_ENTRY(code, message) \
    ErrorCodeEntry                           \
    {                                        \
        (code), #code, (message)             \
    }

// 约束：按 code 严格升序登记；数值来自各模块号段（见 error_codes.h），兜底码排在最后。
constexpr ErrorCodeEntry kErrorCodeTable[] = {
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_SUCCESS, "Success"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_MALLOC_FAILED, "Malloc failed"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_IDX_OUT_OF_RANGE, "Input index array out of bound"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_ENUM_INVALID, "Enum invalid"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_PARAM_NULL, "Input param NULL"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_PARAM_INVALID, "Input param invalid"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_PARAM_OUT_OF_RANGE, "Input param out of range"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_PARAM_EMPTY, "Param empty"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_BUFFER_OVERFLOW, "Buffer overflow"),
    MAKE_ERROR_CODE_ENTRY(ERR_DATE_TIME_MONTH_INVALID, "Month invalid"),
    MAKE_ERROR_CODE_ENTRY(ERR_DATE_TIME_WEEKDAY_INVALID, "Weekday invalid"),
    MAKE_ERROR_CODE_ENTRY(ERR_DATE_TIME_TIMEZONE_INVALID, "Time zone invalid"),
    MAKE_ERROR_CODE_ENTRY(ERR_DATE_TIME_TIMESTAMP_INVALID, "Timestamp invalid"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_NOT_FOUND, "Target not found"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_PERMISSION_DENIED, "Permission denied"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_PATH_TOO_LONG, "Path too long"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_ALREADY_EXISTS, "File already exists"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_NOT_DIRECTORY, "Target not directory"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_NOT_FILE, "Target not file"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_IO_ERROR, "IO error"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_DIR_NOT_EMPTY, "Directory not empty"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_PATH_INVALID, "Path invalid"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_SHARING_VIOLATION, "Sharing violation"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_IS_A_DIRECTORY, "Target is a directory"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_FILE_NOT_OPEN, "File not open"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_PATH_UTF8_INVALID, "Path string is not valid UTF-8"),
    MAKE_ERROR_CODE_ENTRY(ERR_FILESYS_PATH_ENCODE_FAILED, "Path cannot be encoded as UTF-8"),
    MAKE_ERROR_CODE_ENTRY(ERR_CONTAINER_OVERFLOW, "Container overflow"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_SYSTEM_ERROR, "System error"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_GENERIC_ERROR, "Generic error"),
    MAKE_ERROR_CODE_ENTRY(ERR_COMM_UNKNOWN_ERROR, "Unknown error"),
};

#undef MAKE_ERROR_CODE_ENTRY

constexpr bool is_error_code_table_sorted() noexcept
{
    for (std::size_t i = 1; i < std::size(kErrorCodeTable); ++i) {
        if (!(kErrorCodeTable[i - 1].code < kErrorCodeTable[i].code)) {
            return false;
        }
    }
    return true;
}
static_assert(is_error_code_table_sorted(), "kErrorCodeTable must be sorted by code and unique");

const ErrorCodeEntry* find_error_code_entry(ErrorCode err_code) noexcept
{
    const auto* it = std::lower_bound(
        std::begin(kErrorCodeTable),
        std::end(kErrorCodeTable),
        err_code,
        [](const ErrorCodeEntry& entry, ErrorCode value) { return entry.code < value; });
    return (it != std::end(kErrorCodeTable) && it->code == err_code) ? it : nullptr;
}

constexpr const char* kUnknownCodeName = "ERR_UNKNOWN_CODE";
constexpr const char* kUnknownMessage = "Unknown error code";

}  // namespace

const char* get_error_code_name(ErrorCode err_code)
{
    const ErrorCodeEntry* entry = find_error_code_entry(err_code);
    return entry != nullptr ? entry->name : kUnknownCodeName;
}

const char* get_error_message(ErrorCode err_code)
{
    const ErrorCodeEntry* entry = find_error_code_entry(err_code);
    return entry != nullptr ? entry->message : kUnknownMessage;
}

namespace origin {

std::string format_error_code(ErrorCode err_code)
{
    const ErrorCodeEntry* entry = find_error_code_entry(err_code);
    const std::string name =
        entry != nullptr ? std::string(entry->name) : std::format("UNKNOWN(0x{:016X})", err_code);
    return std::format(R"(code="{}", message="{}")", name, get_error_message(err_code));
}

std::string format_error_code_name(ErrorCode err_code)
{
    const ErrorCodeEntry* entry = find_error_code_entry(err_code);
    const std::string name =
        entry != nullptr ? std::string(entry->name) : std::format("UNKNOWN(0x{:016X})", err_code);
    return std::format(R"(code="{}")", name);
}

}  // namespace origin
