/**
 * @file error_code_conversion.hpp
 * @brief 错误码转换内部实现。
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
 * bad_alloc 映射 ERR_COMM_MALLOC_FAILED，未识别的异常类型回退 ERR_COMM_GENERIC_ERROR。
 */
[[nodiscard]] ErrorCode to_error_code(const std::exception& ex);

/**
 * @brief 清零 errno 与 Windows 的 _doserrno。
 *
 * 在可能设置 errno 的 IO 操作前调用，避免失败后读到上一次残留的错误。
 */
void reset_io_errno() noexcept;

/**
 * @brief 把 IO 失败时的 errno 映射为 Origin ErrorCode。
 *
 * Windows 下优先用 _doserrno 映射 Win32 错误（如共享冲突），未命中时回退 errno；
 * 无法映射时返回 ERR_FILESYS_IO_ERROR。
 */
[[nodiscard]] ErrorCode to_error_code_from_io_error(int err);

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_ERROR_CODE_CONVERSION_HPP
