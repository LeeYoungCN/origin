/**
 * @file entry_type.hpp
 * @brief 内部文件系统入口类型查询。
 * @details 仅供 Utils 内部使用，不对外暴露；公共接口仍是
 *          origin::filesystem::get_entry_type(std::string_view)。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_ENTRY_TYPE_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_ENTRY_TYPE_HPP

#include <filesystem>
#include <string_view>

#include "origin/common/types/filesystem_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 查询原生路径对应的入口类型，不跟随符号链接。
 * @param path 已转换好的原生文件系统路径；UTF-8 校验由公共入口负责。
 * @param display_path 用于日志的 UTF-8 路径文本；调用方已有原始 UTF-8 文本时直接传入，
 *                     避免失败分支再做一次原生路径到 UTF-8 的转换。
 * @return 入口类型；路径不存在（含路径中间段不是目录）返回 NONEXISTENT，
 *         其它查询失败或未知类型返回 UNKNOWN。
 * @note 内部函数，不导出到公共头文件；调用方保证 path 来自 utf8_to_path。
 *       display_path 为空时退化为从 path 转换，无法转换时日志中记录 `<invalid UTF-8>`。
 */
[[nodiscard]] EntryType get_entry_type(const std::filesystem::path& path,
                                       std::string_view display_path = "");

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_ENTRY_TYPE_HPP
