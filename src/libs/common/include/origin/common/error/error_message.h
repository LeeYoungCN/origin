/**
 * @file error_message.h
 * @brief 错误码文案统一查询接口。
 */
#ifndef ORIGIN_COMMON_ERROR_ERROR_MESSAGE_H
#define ORIGIN_COMMON_ERROR_ERROR_MESSAGE_H

#include "origin/common/common_api.h"
#include "origin/common/types/error_code_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 按 category + id 查询错误码的可读文案。
 *
 * 对任意模块产生的错误码都适用：调用方不需要知道错误码来自哪个接口或模块。
 * 成功码（0）返回 "success"；保留位非 0、未知 category 或未知 id 返回
 * "Unknown error code"。文案只用于展示，不要解析文本做逻辑判断。
 *
 * 返回静态存储期字符串，调用方不需要释放，进程生命周期内有效。
 */
COMMON_API const char* get_error_message(ErrorCode err_code);

#ifdef __cplusplus
}
#endif

#endif  // ORIGIN_COMMON_ERROR_ERROR_MESSAGE_H
