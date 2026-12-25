/**
 * @file filesystem.h
 * @brief 文件系统封装（std::filesystem 的薄封装层）
 *
 *
 * ## 为什么不用裸 std::filesystem
 *
 * 1. ABI 隔离：std::filesystem::path 在 MSVC 下是 std::wstring，在
 *    libstdc++ / libc++ / MinGW 下是 std::string，公共头暴露它会将 ABI
 *    绑死到具体标准库实现。本层对外只用 std::string（UTF-8）。
 * 2. 错误处理统一：不向调用方抛异常，可失败接口统一返回 `ErrorCode`，
 *    需要产出值的用出参；错误文本用 `get_error_message(code)` 获取。
 * 3. 平台差异：Windows 长路径、UTF-8 ↔ UTF-16、分隔符归一化集中在这里处理。
 * 4. 可替换：将来更换实现（或去掉 std::filesystem）不影响调用方。
 *
 * ## 路径约定
 *
 * - 所有路径参数与返回值都是 UTF-8 字符串；Windows 内部再转 UTF-16 调用系统 API。
 * - 输入分隔符 `\` 和 `/` 都接受；返回值使用平台原生分隔符
 *   （Windows 为 `\`，POSIX 为 `/`）。
 * - 未特别说明时，相对路径相对于**当前工作目录**。
 * - 只有明确写了"要求存在"的接口才访问磁盘，其余是纯词法操作。
 * - 失败返回错误码（`ErrorCode`）或空字符串 / 0，具体见各接口说明。
 * - 公共头只暴露 UTF-8 的 `std::string` / `std::string_view`，不暴露 `std::filesystem::path`；
 *   公共入口统一先做一次 UTF-8 与原生路径转换，再调用内部 `detail` 层。
 */
#ifndef ORIGIN_FILESYSTEM_FILESYSTEM_H
#define ORIGIN_FILESYSTEM_FILESYSTEM_H

#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "origin/common/types/date_time_types.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/utils/utils_api.h"

namespace origin::filesystem {

/**
 * @brief 判断指定路径的文件系统条目类型，保留查询失败的错误码
 *
 * 该函数使用 C++17 标准文件系统库，跨平台判断给定路径对应的
 * 文件系统条目类型（如文件、目录、符号链接等），或路径是否不存在。
 *
 * @param path UTF-8 编码的路径字符串（支持相对路径和绝对路径）
 * @param[out] out 成功时写入条目类型；失败时保持不变
 * @return 成功返回 ERR_COMM_SUCCESS（路径不存在时 out 为 Nonexistent；
 *         无法识别的具体文件类型时 out 为 Unknown）；path 不是合法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；路径查询失败（如权限不足）返回映射后的原始错误码
 * @note 返回链接本身的类型，而非链接指向的目标类型。如需获取目标类型，需先解析链接。
 */
[[nodiscard]] UTILS_API ErrorCode get_entry_type(std::string_view path, EntryType& out);

/**
 * @brief 判断指定路径的文件系统条目类型
 *
 * @param path UTF-8 编码的路径字符串（支持相对路径和绝对路径）
 * @return 条目类型；路径不存在返回 EntryType::Nonexistent；
 *         路径无法转换为原生路径，或查询失败（如权限不足）时返回 EntryType::Unknown
 * @note 返回链接本身的类型，而非链接指向的目标类型。如需获取目标类型，需先解析链接。
 */
[[nodiscard]] UTILS_API EntryType get_entry_type(std::string_view path);

/**
 * @brief 获取文件打开模式的显示名称
 * @param overwrite 是否以覆盖模式打开
 * @return 覆盖模式返回 "overwrite"，追加模式返回 "append"；静态存储，仅供日志输出
 */
inline const char* get_file_mode_str(bool overwrite)
{
    return overwrite ? "overwrite" : "append";
}

/**
 * @brief 获取当前工作路径。
 *
 * @param[out] out 当前工作路径；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS，失败返回错误码
 */
[[nodiscard]] UTILS_API ErrorCode get_current_working_directory(std::string& out);

/**
 * @brief 获取当前工作路径（忽略错误码）
 * @return 当前工作路径；获取失败或结果无法编码为 UTF-8 时返回空串
 * @note 与 ErrorCode 重载语义一致；需要错误原因时改用 ErrorCode 版本。
 */
[[nodiscard]] UTILS_API std::string get_current_working_directory();

/**
 * @brief 拼接多个路径片段为完整路径
 * @param parts 路径片段列表
 * @param[out] out 拼接后的完整路径字符串；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS（列表为空时成功，out 为空串）；
 *         片段不是合法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID
 * @note 自动处理不同平台的路径分隔符
 * @note 空片段会被忽略；片段全部为空等价于空列表
 * @note 片段中若出现绝对路径，会替换掉前面已拼接的部分
 *       （std::filesystem::operator/= 语义）
 */
[[nodiscard]] UTILS_API ErrorCode join_paths(const std::vector<std::string>& parts,
                                             std::string& out);

/**
 * @brief 拼接多个路径片段为完整路径（花括号初始化列表重载）
 * @param parts 路径片段列表；元素可以是 `const char*`、`std::string` 或 `std::string_view`
 * @param[out] out 拼接后的完整路径字符串；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS（列表为空时成功，out 为空串）；
 *         片段不是合法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID
 * @note 与 `std::vector<std::string>` 重载语义一致；花括号调用优先匹配本重载，
 *       不再构造临时 `std::string` / `std::vector`
 */
[[nodiscard]] UTILS_API ErrorCode join_paths(std::initializer_list<std::string_view> parts,
                                             std::string& out);

/**
 * @brief 拼接多个路径片段为完整路径（忽略错误码）
 * @param parts 路径片段列表
 * @return 拼接后的完整路径；片段不是合法 UTF-8 时返回空串；空列表返回空串
 * @note 与 ErrorCode 重载语义一致（忽略空片段；绝对路径片段会替换前面已拼接的部分）；
 *       需要错误原因时改用 ErrorCode 版本。
 */
[[nodiscard]] UTILS_API std::string join_paths(const std::vector<std::string>& parts);

/**
 * @brief 拼接多个路径片段为完整路径（花括号初始化列表重载，忽略错误码）
 * @param parts 路径片段列表；元素可以是 `const char*`、`std::string` 或 `std::string_view`
 * @return 拼接后的完整路径；片段不是合法 UTF-8 时返回空串；空列表返回空串
 * @note 与 `std::initializer_list` 的 ErrorCode 重载语义一致；花括号调用优先匹配本重载。
 */
[[nodiscard]] UTILS_API std::string join_paths(std::initializer_list<std::string_view> parts);

/**
 * @brief 纯词法规范化路径（不访问磁盘）
 *
 * 等价于 std::filesystem::path(path).lexically_normal()：
 * - 折叠 `.` 段和多余的分隔符；
 * - 尽量折叠 `..`（在根目录或相对路径开头无法折叠时保留）；
 * - 不解析符号链接，不检查路径是否存在，不改变"相对/绝对"属性；
 * - 空串返回空串。
 *
 * @param path 原始路径（UTF-8）
 * @param[out] out 规范化后的路径；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS，失败返回错误码
 * @see make_absolute_path 需要绝对路径时使用
 */
[[nodiscard]] UTILS_API ErrorCode normalize_path(std::string_view path, std::string& out);

/**
 * @brief 纯词法规范化路径（忽略错误码）
 * @param path 原始路径（UTF-8）
 * @return 规范化后的路径；输入非法 UTF-8 或结果无法编码为 UTF-8 时返回空串；空串返回空串
 * @note 与 ErrorCode 重载语义一致，不访问磁盘；需要错误原因时改用 ErrorCode 版本。
 */
[[nodiscard]] UTILS_API std::string normalize_path(std::string_view path);

/**
 * @brief 将相对路径转为绝对路径
 *
 * 规则：
 * - rel_path 为空时返回 base_dir；base_dir 也为空时返回当前工作目录；
 * - rel_path 为绝对路径时直接使用 rel_path，忽略 base_dir；
 * - Windows 的 `\foo`、`C:foo` 不是绝对路径，但也不与 base_dir 拼接，由
 *   std::filesystem::absolute 按系统语义解析（当前盘根 / 该盘当前目录）；
 * - Windows 下 UNC 路径（`\\server\share` 或 `//server/share`）原样返回，不做词法折叠；
 * - 其余情况按 base_dir / rel_path 拼接；base_dir 为空或为相对路径时按当前工作目录解析；
 * - 不检查路径是否存在，不解析符号链接；结果中的 `.`、`..` 按词法折叠。
 *
 * @param rel_path 相对路径（也允许传绝对路径）
 * @param base_dir 基准目录（传空串表示使用当前工作目录）
 * @param[out] out 绝对路径；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS；rel_path/base_dir 不是合法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；结果无法编码为 UTF-8 返回
 *         ERR_FILESYS_PATH_ENCODE_FAILED；其余失败返回映射后的错误码
 * @see normalize_path 只做词法规范化、不转绝对路径
 */
[[nodiscard]] UTILS_API ErrorCode make_absolute_path(std::string_view rel_path,
                                                     std::string_view base_dir,
                                                     std::string& out);

/**
 * @brief 将路径转为绝对路径（基准目录为当前工作目录）
 * @param path 相对路径（也允许传绝对路径）
 * @param[out] out 绝对路径；失败时不被修改
 * @return 与三参数重载一致
 */
[[nodiscard]] UTILS_API ErrorCode make_absolute_path(std::string_view path, std::string& out);

/**
 * @brief 将相对路径转为绝对路径（值返回）
 * @param rel_path 相对路径（也允许传绝对路径）
 * @param base_dir 基准目录；空串表示当前工作目录（默认空串）
 * @return 绝对路径；失败返回空串
 * @note 与 make_absolute_path 的 ErrorCode 重载语义一致，不访问文件系统；
 *       失败原因用 ErrorCode 版本获取。
 */
[[nodiscard]] UTILS_API std::string absolute_path(std::string_view rel_path,
                                                  std::string_view base_dir = "");

/**
 * @brief 获取路径中的父目录
 * @param path 完整路径（UTF-8）
 * @param[out] out 成功时写入父目录；失败时保持不变
 * @return 成功返回 ERR_COMM_SUCCESS；path 不是合法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；父目录无法编码为 UTF-8 返回
 *         ERR_FILESYS_PATH_ENCODE_FAILED
 * @note 与 std::filesystem::path::parent_path() 的词法语义一致，不访问文件系统；
 *       空路径返回空串，仍返回 ERR_COMM_SUCCESS。
 */
[[nodiscard]] UTILS_API ErrorCode get_parent_path(std::string_view path, std::string& out);

/**
 * @brief 获取路径中的父目录（忽略错误码）
 * @param path 完整路径（UTF-8）
 * @return 父目录；路径非法或无法编码时返回空串
 * @note 与 ErrorCode 重载语义一致：`a/b/` 的父目录是 `a/b`，`a` 的父目录是空串；
 *       空路径也返回空串。
 */
[[nodiscard]] UTILS_API std::string get_parent_path(std::string_view path);

/**
 * @brief 获取路径中的文件名（含扩展名）
 * @param path 完整路径（UTF-8）
 * @param[out] out 成功时写入文件名；失败时保持不变
 * @return 成功返回 ERR_COMM_SUCCESS；path 不是合法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；文件名无法编码为 UTF-8 返回
 *         ERR_FILESYS_PATH_ENCODE_FAILED
 * @note 与 std::filesystem::path::filename() 的词法语义一致，不访问文件系统；
 *       空路径或以分隔符结尾的路径返回空串，仍返回 ERR_COMM_SUCCESS。
 */
[[nodiscard]] UTILS_API ErrorCode get_filename(std::string_view path, std::string& out);

/**
 * @brief 获取路径中的文件名（含扩展名，忽略错误码）
 * @param path 完整路径（UTF-8）
 * @return 文件名；路径非法或无法编码时返回空串
 * @note 与 ErrorCode 重载语义一致：`a/b/` 和空路径返回空串。
 */
[[nodiscard]] UTILS_API std::string get_filename(std::string_view path);

/**
 * @brief 获取文件名去掉最后一段扩展名后的部分
 * @param path 完整路径（UTF-8）
 * @param[out] out 成功时写入 stem；失败时保持不变
 * @return 成功返回 ERR_COMM_SUCCESS；path 不是合法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；stem 无法编码为 UTF-8 返回
 *         ERR_FILESYS_PATH_ENCODE_FAILED
 * @note 与 std::filesystem::path::stem() 的词法语义一致：`archive.tar.gz` →
 *       `archive.tar`，`.gitignore` → `.gitignore`；空路径或以分隔符结尾的路径
 *       返回空串，仍返回 ERR_COMM_SUCCESS。
 */
[[nodiscard]] UTILS_API ErrorCode get_stem(std::string_view path, std::string& out);

/**
 * @brief 获取文件名去掉最后一段扩展名后的部分（忽略错误码）
 * @param path 完整路径（UTF-8）
 * @return stem；路径非法或无法编码时返回空串
 * @note 与 ErrorCode 重载语义一致：空路径和 `a/b/` 返回空串。
 */
[[nodiscard]] UTILS_API std::string get_stem(std::string_view path);

/**
 * @brief 获取文件的扩展名（含.）
 * @param path 完整路径或文件名（UTF-8）
 * @param[out] out 成功时写入扩展名；失败时保持不变
 * @return 成功返回 ERR_COMM_SUCCESS；path 不是合法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；扩展名无法编码为 UTF-8 返回
 *         ERR_FILESYS_PATH_ENCODE_FAILED
 * @note 含前导点；以点开头的文件名（如 `.gitignore`）没有扩展名，返回空串；
 *       空路径或以分隔符结尾的路径返回空串，仍返回 ERR_COMM_SUCCESS。
 */
[[nodiscard]] UTILS_API ErrorCode get_extension(std::string_view path, std::string& out);

/**
 * @brief 获取文件的扩展名（含.，忽略错误码）
 * @param path 完整路径或文件名（UTF-8）
 * @return 文件扩展名（如".txt"），无扩展名、路径非法或无法编码时返回空字符串
 */
[[nodiscard]] UTILS_API std::string get_extension(std::string_view path);

/**
 * @brief 判断路径是否为绝对路径
 * @param path 待判断的路径（UTF-8）
 * @param[out] out 成功时写入判断结果；失败时保持不变
 * @return 成功返回 ERR_COMM_SUCCESS；path 不是合法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID
 * @note 纯词法判断，不访问文件系统；空路径返回 false，仍返回 ERR_COMM_SUCCESS。
 *       Windows 下 UNC、\\?\ 扩展长度路径和 \\.\ 设备路径按绝对路径处理。
 */
[[nodiscard]] UTILS_API ErrorCode is_absolute_path(std::string_view path, bool& out);

/**
 * @brief 判断路径是否为绝对路径（忽略错误码）
 * @param path 待判断的路径（UTF-8）
 * @return 是绝对路径返回true，否则返回false；路径非法时返回false
 * @note 纯词法判断；Windows 下 UNC、扩展长度路径和设备路径按绝对路径处理。
 */
[[nodiscard]] UTILS_API bool is_absolute_path(std::string_view path);

/**
 * @brief 判断路径长度是否超过系统限制
 * @param path 待检查的路径（UTF-8）
 * @return 超过限制返回true，否则返回false
 * @note 按平台原生单位计算：Windows 先转为 UTF-16，比较码元数与 kMaxPathLong
 *       （无法转换的非法 UTF-8 按过长处理）；POSIX 直接比较 UTF-8 字节数与
 *       kMaxPathStd。仅作快速预检。
 */
[[nodiscard]] UTILS_API bool is_path_too_long(std::string_view path);

/**
 * @brief 判断路径是否为普通文件
 * @param path 待判断的路径（UTF-8）
 * @param[out] out 成功时写入判断结果；失败时保持不变
 * @return 成功返回 ERR_COMM_SUCCESS；path 不是合法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；路径查询失败（如权限不足）返回映射后的原始错误码
 * @note 路径不存在或不是普通文件时仍返回 ERR_COMM_SUCCESS，out 为 false；
 *       查询失败时 out 保持不变。
 */
[[nodiscard]] UTILS_API ErrorCode is_file(std::string_view path, bool& out);

/**
 * @brief 判断路径是否为普通文件
 * @param path 文件路径
 * @return 是普通文件返回true，否则返回false
 * @note 该接口只返回布尔值：路径非法、权限不足、路径过长等错误也会返回false，
 *       不区分“不存在”和“无法访问”。
 */
UTILS_API bool is_file(std::string_view path);

/**
 * @brief 创建空文件
 * @param path 要创建的文件路径（UTF-8）
 * @return 成功返回 ERR_COMM_SUCCESS；路径非法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；文件路径为目录等非普通文件返回
 *         ERR_FILESYS_NOT_FILE；其他失败返回对应错误码
 * @note 若文件已存在，直接返回成功，不会截断或修改内容。
 */
[[nodiscard]] UTILS_API ErrorCode create_file(std::string_view path);

/**
 * @brief 删除文件
 * @param path 要删除的文件路径（UTF-8）
 * @return 成功返回 ERR_COMM_SUCCESS；文件不存在也返回成功；路径非法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；路径存在但不是普通文件返回
 *         ERR_FILESYS_NOT_FILE；其他失败返回对应错误码
 * @note 删除不存在的文件视为成功，保持幂等。
 */
[[nodiscard]] UTILS_API ErrorCode delete_file(std::string_view path);

/**
 * @brief 复制文件
 * @param src 源文件路径（UTF-8）
 * @param dest 目标文件路径（UTF-8）
 * @param overwrite 若目标已存在，是否覆盖（默认为 false）
 * @return 成功返回 ERR_COMM_SUCCESS；源或目标路径非法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；源文件不存在返回 ERR_FILESYS_NOT_FOUND；
 *         源文件不是普通文件，或目标存在但不是普通文件，返回 ERR_FILESYS_NOT_FILE；
 *         目标已存在且 overwrite 为 false 返回 ERR_FILESYS_ALREADY_EXISTS；
 *         其他失败返回对应错误码
 */
[[nodiscard]] UTILS_API ErrorCode copy_file(std::string_view src,
                                            std::string_view dest,
                                            bool overwrite = false);

/**
 * @brief 移动文件
 * @param src 源文件路径（UTF-8）
 * @param dest 目标文件路径（UTF-8）
 * @param overwrite 若目标已存在，是否覆盖（默认为 false）
 * @return 成功返回 ERR_COMM_SUCCESS；源或目标路径非法 UTF-8 返回
 *         ERR_FILESYS_PATH_UTF8_INVALID；源文件不存在返回 ERR_FILESYS_NOT_FOUND；
 *         源文件不是普通文件，或目标存在但不是普通文件，返回 ERR_FILESYS_NOT_FILE；
 *         目标已存在且 overwrite 为 false 返回 ERR_FILESYS_ALREADY_EXISTS；
 *         其他失败返回对应错误码
 */
[[nodiscard]] UTILS_API ErrorCode rename_file(std::string_view src,
                                              std::string_view dest,
                                              bool overwrite = false);

/**
 * @brief 读取文本文件内容
 * @details 按文本模式读取（Windows 下 CRLF 转换为 LF）；读取失败时不修改 out。
 *          文本/二进制语义对照：本接口与 write_text_file 走文本模式，
 *          read_binary_file / write_binary_file 不做换行或控制字符转换；
 *          FileWriter 始终以 binary 模式写入，write_line 固定追加 LF。
 * @param path 文本文件路径（UTF-8）
 * @param[out] out 文件内容；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS；路径非法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID；
 *         路径查询失败（如权限不足）返回映射后的原始错误码；文件不存在返回
 *         ERR_FILESYS_NOT_FOUND，存在但不是文件返回 ERR_FILESYS_NOT_FILE；
 *         打开失败按 errno 映射，取不到 errno 时回退 ERR_FILESYS_IO_ERROR；
 *         读循环失败返回 ERR_FILESYS_IO_ERROR
 * @note std::ifstream 读取失败只置流状态，不保证产生 errno，因此读循环失败无法进一步
 *       细分错误码，固定回退 ERR_FILESYS_IO_ERROR；这是设计决定，不是待修缺陷。
 */
[[nodiscard]] UTILS_API ErrorCode read_text_file(std::string_view path, std::string& out);

/**
 * @brief 读取文本文件内容（值返回便捷重载）
 * @details 等价于调用上方 read_text_file(path, out) 并忽略其错误码；不抛异常。
 *          需要区分错误原因时改用 ErrorCode 版本。
 * @param path 文本文件路径（UTF-8）
 * @return 成功返回文件内容；失败返回空串
 */
[[nodiscard]] UTILS_API std::string read_text_file(std::string_view path);

/**
 * @brief 读取二进制文件内容
 * @details 按二进制模式读取，不做换行或控制字符转换；读取失败时不修改 out。
 *          文本/二进制语义对照见 read_text_file 的说明。
 * @param path 二进制文件路径（UTF-8）
 * @param[out] out 文件内容；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS；路径非法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID；
 *         路径查询失败（如权限不足）返回映射后的原始错误码；文件不存在返回
 *         ERR_FILESYS_NOT_FOUND，存在但不是文件返回 ERR_FILESYS_NOT_FILE；
 *         打开失败按 errno 映射，取不到 errno 时回退 ERR_FILESYS_IO_ERROR；
 *         读循环失败返回 ERR_FILESYS_IO_ERROR
 * @note 同 read_text_file：读循环失败固定回退 ERR_FILESYS_IO_ERROR。
 */
[[nodiscard]] UTILS_API ErrorCode read_binary_file(std::string_view path,
                                                   std::vector<uint8_t>& out);

/**
 * @brief 读取二进制文件内容（值返回便捷重载）
 * @details 等价于调用上方 read_binary_file(path, out) 并忽略其错误码；不抛异常。
 *          需要区分错误原因时改用 ErrorCode 版本。
 * @param path 二进制文件路径（UTF-8）
 * @return 成功返回文件内容；失败返回空 vector
 */
[[nodiscard]] UTILS_API std::vector<uint8_t> read_binary_file(std::string_view path);

/**
 * @brief 写入文本内容到文件
 * @details 目标不存在时创建文件；overwrite=false 时追加，true 时覆盖；Windows 下按文本模式写入，
 *          换行符会转换为 CRLF；不会创建父目录。按文本模式写入对应 read_text_file，
 *          write_binary_file / read_binary_file 不做换行或控制字符转换；FileWriter 则是
 *          binary 写入，统一 LF。
 * @param path 目标文件路径（UTF-8）
 * @param content 要写入的文本内容
 * @param overwrite 是否以覆盖模式写入（默认为false，追加模式）
 * @return 成功返回 ERR_COMM_SUCCESS；路径非法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID；
 *         路径查询失败（如权限不足）返回映射后的原始错误码；目标存在但不是普通文件返回
 *         ERR_FILESYS_NOT_FILE；打开、写入或关闭失败返回按 errno 映射的错误码，
 *         取不到 errno 时回退 ERR_FILESYS_IO_ERROR
 * @note 本接口默认追加，而 write_binary_file 默认覆盖。两者默认值不同是既有对外行为，
 *       修改会静默改变已有调用方的结果，故保持不变；需要明确语义时请显式传入 overwrite。
 */
[[nodiscard]] UTILS_API ErrorCode write_text_file(std::string_view path,
                                                  std::string_view content,
                                                  bool overwrite = false);

/**
 * @brief 写入二进制内容到文件
 * @details 目标不存在时创建文件；overwrite=true 时截断覆盖（默认），false 时追加；
 *          始终按二进制模式写入，不做换行或控制字符转换；不会创建父目录。
 *          文本/二进制语义对照见 write_text_file 的说明。
 * @param path 目标文件路径（UTF-8）
 * @param content 要写入的二进制内容，允许包含 NUL 字节
 * @param overwrite 是否覆盖已有内容（默认为 true，false 为追加）
 * @return 成功返回 ERR_COMM_SUCCESS；路径非法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID；
 *         路径查询失败（如权限不足）返回映射后的原始错误码；目标存在但不是普通文件返回
 *         ERR_FILESYS_NOT_FILE；打开、写入或关闭失败返回按 errno 映射的错误码，
 *         取不到 errno 时回退 ERR_FILESYS_IO_ERROR
 * @note 本接口默认覆盖，而 write_text_file 默认追加；默认值差异刻意保留以维持源码兼容，
 *       详见 write_text_file 的说明。
 */
[[nodiscard]] UTILS_API ErrorCode write_binary_file(std::string_view path,
                                                    std::string_view content,
                                                    bool overwrite = true);

/**
 * @brief 获取文件大小（字节数）
 * @details 路径按 UTF-8 解释，内部统一经 utf8_to_path 转换为本机路径。
 * @param path 文件路径（UTF-8）
 * @param[out] out 文件大小（字节）；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS；路径非法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID；
 *         路径查询失败（如权限不足）返回映射后的原始错误码；文件不存在返回
 *         ERR_FILESYS_NOT_FOUND，存在但不是普通文件返回 ERR_FILESYS_NOT_FILE；
 *         读取大小失败返回映射后的错误码，大小超出 FileSize 范围返回 ERR_FILESYS_IO_ERROR
 */
[[nodiscard]] UTILS_API ErrorCode get_file_size(std::string_view path, FileSize& out);

/**
 * @brief 获取文件大小（值返回便捷重载）
 * @details 等价于调用上方 get_file_size(path, out) 并忽略其错误码；不抛异常。
 *          需要区分错误原因时改用 ErrorCode 版本。
 * @param path 文件路径（UTF-8）
 * @return 成功返回文件大小（字节）；失败返回 0
 */
[[nodiscard]] UTILS_API FileSize get_file_size(std::string_view path);

/**
 * @brief 获取文件的最后修改时间
 * @details 路径按 UTF-8 解释，内部统一经 utf8_to_path 转换为本机路径：Windows 用
 *          GetFileAttributesExW 读取 ftLastWriteTime 并换算为 Unix 毫秒时间戳，POSIX 用
 *          fs::last_write_time 的 std::error_code 重载，不抛异常。
 * @param path 文件路径（UTF-8）
 * @param[out] out 毫秒级时间戳（Unix 纪元基准）；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS；路径非法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID；
 *         路径查询失败（如权限不足）返回映射后的原始错误码；文件不存在返回
 *         ERR_FILESYS_NOT_FOUND，存在但不是普通文件返回 ERR_FILESYS_NOT_FILE；
 *         读取最后修改时间失败返回映射后的错误码
 */
[[nodiscard]] UTILS_API ErrorCode get_file_modify_time(std::string_view path, TimestampMs& out);

/**
 * @brief 获取文件的最后修改时间（值返回便捷重载）
 * @details 等价于调用上方 get_file_modify_time(path, out) 并忽略其错误码；不抛异常。
 *          需要区分错误原因时改用 ErrorCode 版本。
 * @param path 文件路径（UTF-8）
 * @return 成功返回毫秒级时间戳（Unix 纪元基准）；失败返回 0
 */
[[nodiscard]] UTILS_API TimestampMs get_file_modify_time(std::string_view path);

/**
 * @brief 获取文件的详细信息
 * @details 路径按 UTF-8 解释，内部统一经 utf8_to_path 转换为本机路径；大小与最后修改时间
 *          复用内部实现，一次调用只做一次路径转换。
 * @param path 文件路径（UTF-8）
 * @param[out] out 文件信息（路径/类型/大小/修改时间）；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS；路径非法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID；
 *         路径查询失败（如权限不足）返回映射后的原始错误码；路径不存在返回
 *         ERR_FILESYS_NOT_FOUND，存在但不是普通文件返回 ERR_FILESYS_NOT_FILE；
 *         读取大小或最后修改时间失败返回映射后的错误码
 */
[[nodiscard]] UTILS_API ErrorCode get_file_info(std::string_view path, FileInfo& out);

/**
 * @brief 获取文件的详细信息（值返回便捷重载）
 * @details 等价于调用上方 get_file_info(path, out) 并忽略其错误码；不抛异常。
 *          需要区分错误原因时改用 ErrorCode 版本。
 * @param path 文件路径（UTF-8）
 * @return 成功返回文件信息；失败返回默认构造的 FileInfo（path 为空、type 为
 *         Nonexistent、size 与 modify_time 为 0）
 */
[[nodiscard]] UTILS_API FileInfo get_file_info(std::string_view path);

/**
 * @brief 判断路径是否为目录
 * @param path 待判断的路径（UTF-8）
 * @param[out] out 成功时写入判断结果；失败时保持不变
 * @return 成功返回 ERR_COMM_SUCCESS；path 为空返回 ERR_COMM_PARAM_EMPTY；path 不是
 *         合法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID；路径查询失败（如权限不足）
 *         返回映射后的原始错误码
 * @note 路径不存在或不是目录时仍返回 ERR_COMM_SUCCESS，out 为 false；
 *       查询失败时 out 保持不变。
 */
[[nodiscard]] UTILS_API ErrorCode is_directory(std::string_view path, bool& out);

/**
 * @brief 判断路径是否为目录
 * @param path 目录路径
 * @return 是目录返回true，否则返回false
 * @note 该接口只返回布尔值：权限不足、路径过长等错误也会返回false，
 *       不区分“不存在”和“无法访问”。
 */
[[nodiscard]] UTILS_API bool is_directory(std::string_view path);

/**
 * @brief 创建目录
 * @param path 要创建的目录路径
 * @param recursive 是否递归创建父目录（默认为true）
 * @return 成功返回 ERR_COMM_SUCCESS，失败返回错误码；path 为空返回
 *         ERR_COMM_PARAM_EMPTY；path 不是合法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID
 */
[[nodiscard]] UTILS_API ErrorCode create_directory(std::string_view path, bool recursive = true);

/**
 * @brief 删除目录
 * @param path 要删除的目录路径
 * @param recursive 是否递归删除非空目录（默认为true）
 * @return 成功返回 ERR_COMM_SUCCESS，失败返回错误码；path 为空返回
 *         ERR_COMM_PARAM_EMPTY；path 不是合法 UTF-8 返回 ERR_FILESYS_PATH_UTF8_INVALID
 */
[[nodiscard]] UTILS_API ErrorCode delete_directory(std::string_view path, bool recursive = true);

}  // namespace origin::filesystem
#endif  // ORIGIN_FILESYSTEM_FILESYSTEM_H
