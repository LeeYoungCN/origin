/**
 * @file error_message.h
 * @brief 错误码名称、文案与格式化统一查询接口。
 */
#ifndef ORIGIN_COMMON_ERROR_ERROR_MESSAGE_H
#define ORIGIN_COMMON_ERROR_ERROR_MESSAGE_H

#include "origin/common/common_api.h"
#include "origin/common/types/error_code_types.h"

#ifdef __cplusplus
#include <string>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 查询错误码的稳定符号名。
 *
 * 对任意模块产生的错误码都适用：调用方不需要知道错误码来自哪个接口或模块。
 * 成功码（0）返回 "ERR_COMM_SUCCESS"；未登记的值返回 "ERR_UNKNOWN_CODE"。
 *
 * 返回静态存储期字符串，调用方不需要释放，进程生命周期内有效。
 */
COMMON_API const char* get_error_code_name(ErrorCode err_code);

/**
 * @brief 查询错误码的可读文案。
 *
 * 对任意模块产生的错误码都适用：调用方不需要知道错误码来自哪个接口或模块。
 * 成功码（0）返回 "Success"；未登记的值返回 "Unknown error code"。
 * 文案只用于展示，不要解析文本做逻辑判断。
 *
 * 返回静态存储期字符串，调用方不需要释放，进程生命周期内有效。
 */
COMMON_API const char* get_error_message(ErrorCode err_code);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
namespace origin {

/**
 * @brief 将错误码格式化为固定文本：code="...", message="..."。
 *
 * 未登记的错误码名称输出为 UNKNOWN(0x...)，用于排查原始数值；
 * message 原样取自错误码表，因此表内文案不得含引号、反斜杠或控制字符（由单测校验）。
 */
COMMON_API std::string format_error_code(ErrorCode err_code);

/**
 * @brief 将错误码格式化为日志字段：code="..."。
 *
 * 仅输出稳定符号名，不附带错误码表文案；message 供对外展示使用
 * （get_error_message / format_error_code）。未登记的错误码输出为
 * code="UNKNOWN(0x...)"，便于排查原始数值。
 */
COMMON_API std::string format_error_code_name(ErrorCode err_code);

}  // namespace origin
#endif

#endif  // ORIGIN_COMMON_ERROR_ERROR_MESSAGE_H
