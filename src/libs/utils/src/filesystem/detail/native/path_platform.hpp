/**
 * @file path_platform.hpp
 * @brief 路径接口的平台差异封装。
 * @details 仅供 Utils 内部使用：集中 Windows/POSIX 在绝对化、词法规范化、UNC 判定和
 *          路径长度限制上的差异，业务层不直接包含平台头文件。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_PATH_PLATFORM_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_PATH_PLATFORM_HPP

#include <filesystem>
#include <string_view>
#include <system_error>

#include "origin/common/types/error_code_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 判断路径是否以双分隔符开头（UNC 或设备路径前缀）。
 * @return Windows 上按字符串前缀判断；POSIX 上恒为 false。
 */
[[nodiscard]] bool is_unc_path(const std::filesystem::path& path);

/**
 * @brief 判断路径是否是当前平台的绝对路径。
 * @details Windows 上把 UNC 前缀也视为绝对路径，与 MSVC 的行为保持一致；
 *          POSIX 上等价于 std::filesystem::path::is_absolute()。
 */
[[nodiscard]] bool is_platform_absolute(const std::filesystem::path& path);

/**
 * @brief 按平台规则把路径转为绝对路径。
 * @details Windows 调用 GetFullPathNameW；POSIX 调用 std::filesystem::absolute
 *          并做词法规范化。失败时 out 的内容未定义。
 */
[[nodiscard]] ErrorCode absolute_native(const std::filesystem::path& path,
                                        std::filesystem::path& out);

/**
 * @brief 按平台规则做词法规范化。
 * @details Windows 上绕开 MinGW libstdc++ 对 UNC 根的折叠；其他平台直接调用
 *          lexically_normal()。
 */
[[nodiscard]] std::filesystem::path normalize_native(const std::filesystem::path& path);

/**
 * @brief 删除空目录（非递归），返回原始系统错误码。
 * @details Windows 使用 RemoveDirectoryW，避免 MinGW 的 std::filesystem::remove
 *          把非空目录误报为 access denied；POSIX 使用 std::filesystem::remove。
 * @return 成功返回空的 std::error_code；失败返回系统错误码，由调用方通过
 *         to_error_code 映射为 Origin ErrorCode。
 */
[[nodiscard]] std::error_code remove_directory_native(const std::filesystem::path& path);

/**
 * @brief 判断 UTF-8 路径是否超过平台路径长度限制。
 * @details Windows 按 UTF-16 码元数计算，POSIX 按字节数计算。
 */
[[nodiscard]] bool is_path_too_long_utf8(std::string_view path);

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_PATH_PLATFORM_HPP
