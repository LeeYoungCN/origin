/**
 * @file error_message.cpp
 * @brief 错误码文案查询实现。
 */
#include "origin/common/error/error_message.h"

#include "origin/common/error/error_codes.h"
#include "origin/common/types/error_code_types.h"

const char* get_error_message(ErrorCode err_code)
{
    switch (err_code) {
        case ERR_COMM_SUCCESS:
            return "success";

        case ERR_COMM_MALLOC_FAILED:
            return "malloc failed";
        case ERR_COMM_IDX_OUT_OF_RANGE:
            return "Input index array out of bound";
        case ERR_COMM_ENUM_INVALID:
            return "Enum invalid";
        case ERR_COMM_PARAM_NULL:
            return "Input param NULL";
        case ERR_COMM_PARAM_INVALID:
            return "Input param invalid";
        case ERR_COMM_PARAM_OUT_OF_RANGE:
            return "Input param out of range";
        case ERR_COMM_PARAM_EMPTY:
            return "Param empty";
        case ERR_COMM_BUFFER_OVERFLOW:
            return "Buffer overflow";
        case ERR_COMM_SYSTEM_ERROR:
            return "System error";
        case ERR_COMM_GENERIC_ERROR:
            return "Generic error";
        case ERR_COMM_UNKNOWN_ERROR:
            return "Unknown error";

        case ERR_DATE_TIME_MONTH_INVALID:
            return "Month invalid";
        case ERR_DATE_TIME_WEEKDAY_INVALID:
            return "Weekday invalid";
        case ERR_DATE_TIME_TIMEZONE_INVALID:
            return "Time zone invalid";
        case ERR_DATE_TIME_TIMESTAMP_INVALID:
            return "Timestamp invalid";

        case ERR_FILESYS_NOT_FOUND:
            return "Target not found";
        case ERR_FILESYS_PERMISSION_DENIED:
            return "Permission denied";
        case ERR_FILESYS_PATH_TOO_LONG:
            return "Path too long";
        case ERR_FILESYS_ALREADY_EXISTS:
            return "File already exists";
        case ERR_FILESYS_NOT_DIRECTORY:
            return "Target not directory";
        case ERR_FILESYS_NOT_FILE:
            return "Target not file";
        case ERR_FILESYS_IO_ERROR:
            return "IO error";
        case ERR_FILESYS_DIR_NOT_EMPTY:
            return "Directory not empty";
        case ERR_FILESYS_PATH_INVALID:
            return "Path invalid";
        case ERR_FILESYS_SHARING_VIOLATION:
            return "Sharing violation";
        case ERR_FILESYS_IS_A_DIRECTORY:
            return "Target is a directory";
        case ERR_FILESYS_FILE_NOT_OPEN:
            return "File not open";
        case ERR_FILESYS_PATH_UTF8_INVALID:
            return "Path string is not valid UTF-8";
        case ERR_FILESYS_PATH_ENCODE_FAILED:
            return "Path cannot be encoded as UTF-8";

        case ERR_CONTAINER_OVERFLOW:
            return "Container overflow";

        default:
            return "Unknown error code";
    }
}
