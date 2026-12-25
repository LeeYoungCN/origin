/**
 * @file file_platform.hpp
 * @brief 文件元数据接口的平台差异封装。
 * @details 仅供 Utils 内部使用：集中 Windows/POSIX 获取文件修改时间的差异，
 *          不写日志，失败时返回映射后的错误码。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_FILE_PLATFORM_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_FILE_PLATFORM_HPP

#include <filesystem>

#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 获取原生文件的最后修改时间。
 * @param fs_path 已转换好的原生文件路径。
 * @param[out] out 成功时写入修改时间戳（Unix 纪元基准，毫秒）；失败时保持不变。
 * @return 成功返回 ERR_COMM_SUCCESS；查询失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；不写日志，失败日志由调用方负责。
 */
[[nodiscard]] ErrorCode get_file_modify_time_native(const std::filesystem::path& fs_path,
                                                    TimestampMs& out);

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_FILE_PLATFORM_HPP
