/**
 * @file directory_impl.hpp
 * @brief 内部目录操作接口。
 * @details 仅供 Utils 内部使用，不对外暴露；公共接口仍是
 *          origin::filesystem::is_directory / create_directory / delete_directory。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_DIRECTORY_IMPL_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_DIRECTORY_IMPL_HPP

#include <filesystem>
#include <string_view>

#include "origin/common/types/error_code_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 判断原生路径是否为目录，保留查询失败的错误码。
 * @param fs_path 已转换好的原生目录路径；UTF-8 校验由调用方负责。
 * @param[out] out 查询成功（含路径不存在）时写入判断结果；查询失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `directory="..."`。仅同步使用，不得保存。
 * @return 查询成功（含路径不存在）返回 ERR_COMM_SUCCESS，此时 out 为对应结果；
 *         查询失败返回映射后的原始错误码，out 保持不变。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       查询失败时由 get_entry_type 记录一条带定位文本的 ERR 日志，
 *       调用方只需透传错误码，无需重复记录。
 */
[[nodiscard]] ErrorCode is_directory(const std::filesystem::path& fs_path,
                                     bool& out,
                                     std::string_view param = {});

/**
 * @brief 创建目录，保留创建失败的错误码。
 * @param fs_path 已转换好的原生目录路径；UTF-8 校验由调用方负责。
 * @param recursive 是否递归创建父目录。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `directory="...", recursive=...`。仅同步使用，不得保存。
 * @return 目录已存在或创建成功返回 ERR_COMM_SUCCESS；路径不是目录返回
 *         ERR_FILESYS_NOT_DIRECTORY；查询或创建失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       失败时在错误分支记录一条带定位文本的 ERR 日志并返回错误码，
 *       调用方只需透传错误码，无需重复记录。
 */
[[nodiscard]] ErrorCode create_directory(const std::filesystem::path& fs_path,
                                         bool recursive,
                                         std::string_view param = {});

/**
 * @brief 删除目录，保留删除失败的错误码。
 * @param fs_path 已转换好的原生目录路径；UTF-8 校验由调用方负责。
 * @param recursive 是否递归删除非空目录。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `directory="...", recursive=...`。仅同步使用，不得保存。
 * @return 目录不存在或删除成功返回 ERR_COMM_SUCCESS；路径不是目录返回
 *         ERR_FILESYS_NOT_DIRECTORY；查询或删除失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       失败时在错误分支记录一条带定位文本的 ERR 日志并返回错误码，
 *       调用方只需透传错误码，无需重复记录。
 */
[[nodiscard]] ErrorCode delete_directory(const std::filesystem::path& fs_path,
                                         bool recursive,
                                         std::string_view param = {});
}  // namespace origin::filesystem::detail
#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_DIRECTORY_IMPL_HPP
