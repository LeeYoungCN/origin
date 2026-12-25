/**
 * @file entry_type_impl.hpp
 * @brief 内部文件系统入口类型查询。
 * @details 仅供 Utils 内部使用，不对外暴露；公共接口仍是
 *          origin::filesystem::get_entry_type(std::string_view)。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_ENTRY_TYPE_IMPL_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_ENTRY_TYPE_IMPL_HPP

#include <filesystem>
#include <string_view>

#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 查询原生路径对应的入口类型，保留查询失败的错误码。
 * @param fs_path 已转换好的原生文件系统路径；UTF-8 校验由调用方负责。
 * @param[out] out 查询成功（含路径不存在）时写入入口类型；查询失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `path="..."`。仅同步使用，不得保存。
 * @return 路径存在或不存在（含路径中间段不是目录）返回 ERR_COMM_SUCCESS，
 *         此时 out 为对应类型或 Nonexistent；symlink_status 查询失败返回映射后的
 *         原始错误码，out 保持不变；无法解析的具体类型返回 ERR_COMM_SUCCESS，
 *         out 为 Unknown。
 * @note 内部函数，不导出到公共头文件；调用方保证 path 来自 utf8_to_path。
 *       查询失败时在错误分支记录一条带定位文本的 ERR 日志并返回错误码；类型为
 *       none/unknown 时记录一条 WARN 日志。调用方只需透传错误码，无需重复记录。
 */
[[nodiscard]] ErrorCode get_entry_type(const std::filesystem::path& fs_path,
                                       EntryType& out,
                                       std::string_view param = "");

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_ENTRY_TYPE_IMPL_HPP
