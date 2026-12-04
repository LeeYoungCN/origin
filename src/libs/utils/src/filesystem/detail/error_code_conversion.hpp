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

ErrorCode ConvertSysEcToErrorCode(const std::error_code& ec);

ErrorCode ConvertExceptionToErrorCode(const std::exception& ex);

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_ERROR_CODE_CONVERSION_HPP
