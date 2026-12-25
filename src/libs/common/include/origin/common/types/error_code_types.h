/**
 * @file error_code_types.h
 * @brief 错误码类型定义。
 */
#ifndef COMMON_TYPES_ERROR_CODE_H
#define COMMON_TYPES_ERROR_CODE_H

#include <stdint.h>

// 错误码采用“模块号段 + 段内连续”编号：0 固定为成功，其余错误码从所属模块段的 base + 1 起递增。
typedef uint64_t ErrorCode;

#endif  // COMMON_TYPES_ERROR_CODE_H
