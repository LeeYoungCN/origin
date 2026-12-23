/**
 * @file error_code_types.h
 * @brief 错误码类型与编码宏。
 */
#ifndef COMMON_TYPES_ERROR_CODE_H
#define COMMON_TYPES_ERROR_CODE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef uint64_t ErrorCode;
typedef uint16_t ErrCategory;
typedef uint16_t ErrorId;

// 错误码 layout：非 0 即错误，成功只有 ERR_COMM_SUCCESS(0)。
// 63-48 保留(0) | 47-32 category | 31-16 保留(0) | 15-0 id
#define ERR_RESERVED_MASK 0xFFFF0000FFFF0000ULL  // 保留位(第63~48、31~16位)，必须为0
#define ERR_CATEGORY_MASK 0x0000FFFF00000000ULL  // 错误类别：第47~32位
#define ERR_ID_MASK       0x000000000000FFFFULL  // 具体错误码：第15~0位

// ======================== 移位量(与掩码对应, 无溢出)

#define ERR_CATEGORY_SHIFT 32  // 错误类别左移32位
#define ERR_ID_SHIFT       0   // 具体错误码无需移位

// ======================== 错误码构造宏 ========================
// 每个字段先截断到 16 位再移位，避免超宽值污染相邻字段。
#define MAKE_ERROR(category, errId)                                                       \
    ((ErrorCode)((((uint64_t)(((uint32_t)(category)) & 0xFFFFu)) << ERR_CATEGORY_SHIFT) | \
                 (((uint64_t)(((uint32_t)(errId)) & 0xFFFFu)) << ERR_ID_SHIFT)))
#ifdef __cplusplus
}
#endif
#endif  // COMMON_TYPES_ERROR_CODE_H
