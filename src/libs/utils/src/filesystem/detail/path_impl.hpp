/**
 * @file path_impl.hpp
 * @brief 内部路径操作接口。
 * @details 仅供 Utils 内部使用，不对外暴露；公共接口仍是
 *          origin::filesystem::get_current_working_directory / join_paths / normalize_path /
 *          make_absolute_path / get_parent_path / get_filename / get_stem /
 *          get_extension / is_absolute_path。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_PATH_IMPL_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_PATH_IMPL_HPP

#include <filesystem>
#include <string_view>
#include <vector>

#include "origin/common/types/error_code_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 获取当前工作目录的原生路径，保留查询失败的错误码。
 * @param[out] out 查询成功时写入当前工作目录；失败时保持不变。
 * @return 成功返回 ERR_COMM_SUCCESS；查询失败返回映射后的原始错误码。
 * @note 内部函数，不导出到公共头文件。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode get_current_working_directory(std::filesystem::path& out);

/**
 * @brief 拼接多段原生路径。
 * @param parts 原生路径分段；空分段被忽略。
 * @return 拼接后的原生路径；parts 为空或全为空分段时返回空路径。
 * @note 内部函数，不导出到公共头文件；调用方保证 parts 来自 utf8_to_path。
 *       纯路径拼接不访问文件系统、不会失败，因此不返回 ErrorCode，也不记录日志。
 */
[[nodiscard]] std::filesystem::path join_paths(const std::vector<std::filesystem::path>& parts);

/**
 * @brief 规范化原生路径。
 * @param fs_path 已转换好的原生路径；UTF-8 校验由调用方负责。
 * @return 规范化后的原生路径。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       纯词法操作不访问文件系统、不会失败，因此不返回 ErrorCode，也不记录日志。
 */
[[nodiscard]] std::filesystem::path normalize_path(const std::filesystem::path& fs_path);

/**
 * @brief 将相对路径转换为绝对路径，保留转换失败的错误码。
 * @param fs_rel 已转换好的原生相对路径。
 * @param fs_base 已转换好的原生基准目录；fs_rel 为空时直接使用。
 * @param[out] out 成功时写入绝对路径；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_rel、fs_base 自动生成定位字段。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；转换失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证入参来自 utf8_to_path。
 *       合并后的路径交给三参数重载 make_absolute_path 绝对化；fs_rel 与 fs_base
 * 均为空时返回当前工作目录。
 */
[[nodiscard]] ErrorCode make_absolute_path(const std::filesystem::path& fs_rel,
                                           const std::filesystem::path& fs_base,
                                           std::filesystem::path& out,
                                           std::string_view param = {});

/**
 * @brief 将已合并好的原生路径转换为绝对路径，保留转换失败的错误码。
 * @param fs_path 已合并好的原生路径。
 * @param[out] out 成功时写入绝对路径；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `path="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；转换失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       fs_path 为空时直接返回当前工作目录。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode make_absolute_path(const std::filesystem::path& fs_path,
                                           std::filesystem::path& out,
                                           std::string_view param = {});

/**
 * @brief 获取原生路径的父目录，保留处理失败的错误码。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入父目录；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `path="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；处理失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 */
[[nodiscard]] ErrorCode get_parent_path(const std::filesystem::path& fs_path,
                                        std::filesystem::path& out,
                                        std::string_view param = {});

/**
 * @brief 获取原生路径的文件名，保留处理失败的错误码。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入文件名；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `path="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；处理失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 */
[[nodiscard]] ErrorCode get_filename(const std::filesystem::path& fs_path,
                                     std::filesystem::path& out,
                                     std::string_view param = {});

/**
 * @brief 获取原生路径的主干名，保留处理失败的错误码。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入主干名；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `path="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；处理失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 */
[[nodiscard]] ErrorCode get_stem(const std::filesystem::path& fs_path,
                                 std::filesystem::path& out,
                                 std::string_view param = {});

/**
 * @brief 获取原生路径的扩展名，保留处理失败的错误码。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入扩展名；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `path="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；处理失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 */
[[nodiscard]] ErrorCode get_extension(const std::filesystem::path& fs_path,
                                      std::filesystem::path& out,
                                      std::string_view param = {});

/**
 * @brief 判断原生路径是否为绝对路径。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入判断结果；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `path="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；判断失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 */
[[nodiscard]] ErrorCode is_absolute_path(const std::filesystem::path& fs_path,
                                         bool& out,
                                         std::string_view param = {});

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_PATH_IMPL_HPP
