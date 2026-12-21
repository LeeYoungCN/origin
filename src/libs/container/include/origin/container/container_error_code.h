/**
 * @file container_error_code.h
 * @brief Container 错误码定义。
 */
#ifndef ORIGIN_CONTAINER_ERROR_CODE_H
#define ORIGIN_CONTAINER_ERROR_CODE_H

#include "origin/common/common_error_code.h"
#include "origin/common/types/error_code_types.h"

#define CONTAINER_MODULE_ID 3

typedef enum {
    CONTAINER_ERR_TYPE_CONTAINER
} ContainerErrType;

typedef enum {
    CTN_ERR_ID_OVERFLOW = 1,  ///< 溢出
} ContainerErrId;

#define MAKE_CONTAINER_ERROR(err_id) \
    MAKE_ERROR(ERR_SEV_ERROR, CONTAINER_MODULE_ID, CONTAINER_ERR_TYPE_CONTAINER, err_id)

#define ERR_CONTAINER_OVERFLOW MAKE_CONTAINER_ERROR(CTN_ERR_ID_OVERFLOW)

static inline const char* get_container_err_msg(ErrorCode err_code)
{
    if (err_code == ERR_CONTAINER_OVERFLOW) {
        return "Container overflow";
    }
    // Unknown error code.
    return get_comm_err_msg(err_code);
}

#endif  // ORIGIN_CONTAINER_ERROR_CODE_H
