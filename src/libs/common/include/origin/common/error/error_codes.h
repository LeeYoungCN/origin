/**
 * @file error_codes.h
 * @brief Common 错误目录：全部错误码定义。
 *
 * 编号规则：
 * - ERR_COMM_SUCCESS（0）是唯一成功值，也是唯一从 0 开始的编号；
 * - 每个模块预留 100 个编号（段基址 base 起，段首 base 保留不用）；
 *   除成功码外，错误码从所属段的 base + 1 开始连续追加，段内不得跳号、
 *   不得越出段尾，已登记的数值不得修改、删除或复用；
 * - 现有模块号段：COMM 0–99、DATE_TIME 100–199、FILESYS 200–299、
 *   CONTAINER 300–399；新模块从 400 起按百档顺序领取空段并登记；
 * - 兜底错误码固定占用 10000 起的预留段，位于全表末尾。
 */
#ifndef ORIGIN_COMMON_ERROR_ERROR_CODES_H
#define ORIGIN_COMMON_ERROR_ERROR_CODES_H

// 成功：唯一成功值，其余任何非 0 值都表示错误；COMM 段 0–99 的段首即成功码
#define ERR_COMM_SUCCESS 0ULL

// ======================== Common 通用错误码（段 0–99，错误码从 1 起） ========================

#define ERR_COMM_MALLOC_FAILED      1ULL
#define ERR_COMM_IDX_OUT_OF_RANGE   2ULL
#define ERR_COMM_ENUM_INVALID       3ULL
#define ERR_COMM_PARAM_NULL         4ULL
#define ERR_COMM_PARAM_INVALID      5ULL
#define ERR_COMM_PARAM_OUT_OF_RANGE 6ULL
#define ERR_COMM_PARAM_EMPTY        7ULL
#define ERR_COMM_BUFFER_OVERFLOW    8ULL

// ======================== date_time（段 100–199，错误码从 101 起） ========================

#define ERR_DATE_TIME_MONTH_INVALID     101ULL
#define ERR_DATE_TIME_WEEKDAY_INVALID   102ULL
#define ERR_DATE_TIME_TIMEZONE_INVALID  103ULL
#define ERR_DATE_TIME_TIMESTAMP_INVALID 104ULL

// ======================== filesystem（段 200–299，错误码从 201 起） ========================

#define ERR_FILESYS_NOT_FOUND          201ULL
#define ERR_FILESYS_PERMISSION_DENIED  202ULL
#define ERR_FILESYS_PATH_TOO_LONG      203ULL
#define ERR_FILESYS_ALREADY_EXISTS     204ULL
#define ERR_FILESYS_NOT_DIRECTORY      205ULL
#define ERR_FILESYS_NOT_FILE           206ULL
#define ERR_FILESYS_IO_ERROR           207ULL
#define ERR_FILESYS_DIR_NOT_EMPTY      208ULL
#define ERR_FILESYS_PATH_INVALID       209ULL
#define ERR_FILESYS_SHARING_VIOLATION  210ULL
#define ERR_FILESYS_IS_A_DIRECTORY     211ULL
#define ERR_FILESYS_FILE_NOT_OPEN      212ULL
#define ERR_FILESYS_PATH_UTF8_INVALID  213ULL
#define ERR_FILESYS_PATH_ENCODE_FAILED 214ULL

// ======================== Container（段 300–399，错误码从 301 起） ========================

#define ERR_CONTAINER_OVERFLOW 301ULL

// ======================== 兜底错误码（预留段 10000 起） ========================
// 语义泛化的兜底码：仅在无法确定具体原因时使用，不参与模块号段的连续编号。

#define ERR_COMM_SYSTEM_ERROR  10000ULL
#define ERR_COMM_GENERIC_ERROR 10001ULL
#define ERR_COMM_UNKNOWN_ERROR 10002ULL

#endif  // ORIGIN_COMMON_ERROR_ERROR_CODES_H
