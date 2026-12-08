/**
 * @file path_encoding.hpp
 * @brief UTF-8 字符串与原生文件系统路径之间的内部转换。
 * @details 仅供 Utils 内部使用，不对外暴露 fs::path。Windows 路径以 UTF-16 存储，
 *          需要经过 wide 字符转换；POSIX 路径直接按字节串处理。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_PATH_ENCODING_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_PATH_ENCODING_HPP

#include <filesystem>
#include <string>
#include <string_view>

namespace origin::filesystem::detail {

/**
 * @brief 把 UTF-8 路径文本转换为原生文件系统路径。
 * @param utf8 UTF-8 编码的路径文本。
 * @param out 成功时写入转换后的路径。
 * @return 成功返回 true，失败返回 false；失败时 out 保持不变。
 * @note 空串是有效输入，得到空路径。POSIX 上字节串直接交给 fs::path，不做 UTF-8 校验。
 */
[[nodiscard]] bool path_from_utf8(std::string_view utf8, std::filesystem::path& out);

/**
 * @brief 把原生文件系统路径转换为 UTF-8 路径文本。
 * @param path 原生文件系统路径。
 * @param out 成功时写入 UTF-8 编码的路径文本。
 * @return 成功返回 true，失败返回 false；失败时 out 保持不变。
 * @note POSIX 上返回原生字节串，不保证是合法 UTF-8。
 */
[[nodiscard]] bool path_to_utf8(const std::filesystem::path& path, std::string& out);

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_PATH_ENCODING_HPP
