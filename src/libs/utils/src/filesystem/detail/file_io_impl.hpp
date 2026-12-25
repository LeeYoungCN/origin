/**
 * @file file_io_impl.hpp
 * @brief 内部文件读写操作接口。
 * @details 仅供 Utils 内部使用，不对外暴露；公共接口仍是
 *          origin::filesystem::read_text_file / read_binary_file /
 *          write_text_file / write_binary_file。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_IO_IMPL_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_IO_IMPL_HPP

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/types/error_code_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 读取原生文件的全部内容为文本。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入文件内容；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；文件不存在返回 ERR_FILESYS_NOT_FOUND；不是普通文件
 *         返回 ERR_FILESYS_NOT_FILE；读取失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       文本模式读取，Windows 下会做换行符转换。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode read_text_file(const std::filesystem::path& fs_path,
                                       std::string& out,
                                       std::string_view param = {});

/**
 * @brief 读取原生文件的全部内容为二进制数据。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入文件内容；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；文件不存在返回 ERR_FILESYS_NOT_FOUND；不是普通文件
 *         返回 ERR_FILESYS_NOT_FILE；读取失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       二进制模式读取，不做换行符转换。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode read_binary_file(const std::filesystem::path& fs_path,
                                         std::vector<std::uint8_t>& out,
                                         std::string_view param = {});

/**
 * @brief 写入文本文件。
 * @param fs_path 已转换好的原生路径。
 * @param content 待写入的文本内容。
 * @param overwrite 是否覆盖已有内容；为 false 时追加到文件末尾。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path、overwrite 自动生成 `file="...", overwrite=false`。
 *              仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；路径存在但不是普通文件返回 ERR_FILESYS_NOT_FILE；
 *         打开、写入或关闭失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       文本模式写入，Windows 下会做换行符转换；目标不存在时创建文件，但不创建父目录。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode write_text_file(const std::filesystem::path& fs_path,
                                        std::string_view content,
                                        bool overwrite,
                                        std::string_view param = {});

/**
 * @brief 写入二进制文件。
 * @param fs_path 已转换好的原生路径。
 * @param content 待写入的二进制内容。
 * @param overwrite 是否覆盖已有内容；为 false 时追加到文件末尾。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path、overwrite 自动生成 `file="...", overwrite=false`。
 *              仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；路径存在但不是普通文件返回 ERR_FILESYS_NOT_FILE；
 *         打开、写入或关闭失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       二进制模式写入，不做换行符转换；目标不存在时创建文件，但不创建父目录。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode write_binary_file(const std::filesystem::path& fs_path,
                                          std::string_view content,
                                          bool overwrite,
                                          std::string_view param = {});

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_IO_IMPL_HPP
