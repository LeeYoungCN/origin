/**
 * @file error_code_conversion.hpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2025-07-29
 *
 * @copyright Copyright (c) 2025
 *
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_ERROR_CODE_CONVERSION_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_ERROR_CODE_CONVERSION_HPP

#include <exception>
#include <system_error>

#include "origin/common/types/error_code_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 把 std::error_code 映射为 Origin ErrorCode（best-effort）。
 *
 * 未命中的 generic/system 错误分别回退 ERR_COMM_GENERIC_ERROR /
 * ERR_COMM_SYSTEM_ERROR；未知 category 返回 ERR_COMM_UNKNOWN_ERROR。
 */
[[nodiscard]] ErrorCode to_error_code(const std::error_code& ec);

/**
 * @brief 把标准异常映射为 Origin ErrorCode。
 *
 * filesystem_error / system_error 会保留其错误码的具体映射；
 * bad_alloc 映射 ERR_COMM_MALLOC_FAILED，其余异常回退 ERR_COMM_GENERIC_ERROR。
 */
[[nodiscard]] ErrorCode to_error_code(const std::exception& ex);

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_ERROR_CODE_CONVERSION_HPP
