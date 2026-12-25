/**
 * @file file_impl.hpp
 * @brief 内部文件操作接口。
 * @details 仅供 Utils 内部使用，不对外暴露；公共接口仍是
 *          origin::filesystem::is_file / create_file / delete_file / copy_file /
 *          rename_file / read_text_file / read_binary_file / write_text_file /
 *          write_binary_file / get_file_size / get_file_modify_time / get_file_info。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_IMPL_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_IMPL_HPP

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 判断原生路径是否为普通文件，保留查询失败的错误码。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入判断结果；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；查询失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       失败时透传 get_entry_type 的错误码与日志，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode is_file(const std::filesystem::path& fs_path,
                                bool& out,
                                std::string_view param = {});

/**
 * @brief 创建原生路径对应的文件，已存在且为普通文件时视为成功。
 * @param fs_path 已转换好的原生路径。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；路径存在但不是普通文件返回 ERR_FILESYS_NOT_FILE；
 *         打开失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       文件已存在时记录一条特殊原因的成功 TRACE 日志。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode create_file(const std::filesystem::path& fs_path,
                                    std::string_view param = {});

/**
 * @brief 删除原生路径对应的文件，文件不存在时视为成功。
 * @param fs_path 已转换好的原生路径。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；路径存在但不是普通文件返回 ERR_FILESYS_NOT_FILE；
 *         删除失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       文件不存在时按幂等成功处理并记录 TRACE 日志。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode delete_file(const std::filesystem::path& fs_path,
                                    std::string_view param = {});

/**
 * @brief 复制原生文件。
 * @param fs_src 已转换好的原生源文件路径。
 * @param fs_dest 已转换好的原生目标文件路径。
 * @param overwrite 目标文件已存在时是否覆盖。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_src、fs_dest 自动生成 `src="...", dest="...", overwrite=false`。
 *              仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；源文件不存在返回 ERR_FILESYS_NOT_FOUND；源或目标不是
 *         普通文件返回 ERR_FILESYS_NOT_FILE；目标已存在且不覆盖返回
 *         ERR_FILESYS_ALREADY_EXISTS；复制失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证入参来自 utf8_to_path。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode copy_file(const std::filesystem::path& fs_src,
                                  const std::filesystem::path& fs_dest,
                                  bool overwrite,
                                  std::string_view param = {});

/**
 * @brief 重命名原生文件。
 * @param fs_src 已转换好的原生源文件路径。
 * @param fs_dest 已转换好的原生目标文件路径。
 * @param overwrite 目标文件已存在时是否覆盖。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_src、fs_dest 自动生成 `src="...", dest="...", overwrite=false`。
 *              仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；源文件不存在返回 ERR_FILESYS_NOT_FOUND；源或目标不是
 *         普通文件返回 ERR_FILESYS_NOT_FILE；目标已存在且不覆盖返回
 *         ERR_FILESYS_ALREADY_EXISTS；重命名失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证入参来自 utf8_to_path。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode rename_file(const std::filesystem::path& fs_src,
                                    const std::filesystem::path& fs_dest,
                                    bool overwrite,
                                    std::string_view param = {});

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
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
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
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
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

/**
 * @brief 获取原生文件的大小。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入文件大小（字节）；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；文件不存在返回 ERR_FILESYS_NOT_FOUND；不是普通文件
 *         返回 ERR_FILESYS_NOT_FILE；大小超出 FileSize 范围返回 ERR_FILESYS_IO_ERROR；
 *         查询失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode get_file_size(const std::filesystem::path& fs_path,
                                      FileSize& out,
                                      std::string_view param = {});

/**
 * @brief 获取原生文件的最后修改时间。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入修改时间戳（Unix 纪元基准，毫秒）；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；文件不存在返回 ERR_FILESYS_NOT_FOUND；不是普通文件
 *         返回 ERR_FILESYS_NOT_FILE；查询失败返回映射后的错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       时间查询委托 native::get_file_modify_time_native，失败日志由本函数记录。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode get_file_modify_time(const std::filesystem::path& fs_path,
                                             TimestampMs& out,
                                             std::string_view param = {});

/**
 * @brief 获取原生文件的综合信息。
 * @param fs_path 已转换好的原生路径。
 * @param[out] out 成功时写入文件信息；失败时保持不变。
 * @param param 定位文本，形如 `key="value"`（见 log_format.hpp）；为空时日志由本函数
 *              用 fs_path 自动生成 `file="..."`。仅同步使用，不得保存。
 * @return 成功返回 ERR_COMM_SUCCESS；文件不存在返回 ERR_FILESYS_NOT_FOUND；不是普通文件
 *         返回 ERR_FILESYS_NOT_FILE；大小或修改时间查询失败返回对应错误码。
 * @note 内部函数，不导出到公共头文件；调用方保证 fs_path 来自 utf8_to_path。
 *       成功时写入 type/size/modify_time，out.path 为空串，由调用方写入原始入参。
 *       失败时在错误分支记录一条 ERR 日志并返回错误码，调用方只需透传错误码。
 */
[[nodiscard]] ErrorCode get_file_info(const std::filesystem::path& fs_path,
                                      FileInfo& out,
                                      std::string_view param = {});

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_IMPL_HPP
