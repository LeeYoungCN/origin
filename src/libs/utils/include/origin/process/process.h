/**
 * @file process.h
 * @brief 进程信息查询接口。
 */
#ifndef ORIGIN_PROCESS_PROCESS_H
#define ORIGIN_PROCESS_PROCESS_H

#include <string>

#include "origin/common/types/error_code_types.h"
#include "origin/common/types/process_types.h"

#include "origin/utils/utils_api.h"

namespace origin::process {

/**
 * @brief 获取当前进程可执行文件的绝对路径
 * @param[out] out 可执行文件的绝对路径（UTF-8）；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS，失败返回错误码
 * @note 不同平台实现方式不同：
 *       - Windows: 通过 GetModuleFileNameW 获取
 *       - Linux: 通过 /proc/self/exe 符号链接获取
 *       - macOS: 通过 _NSGetExecutablePath 获取
 */
[[nodiscard]] UTILS_API ErrorCode get_executable_path(std::string& out);

[[nodiscard]] UTILS_API std::string get_executable_path();

/**
 * @brief 获取当前进程可执行文件所在目录
 *
 * 等价于对 get_executable_path() 的结果取所在目录。
 *
 * @param[out] out 目录的绝对路径（UTF-8）；失败时不被修改
 * @return 成功返回 ERR_COMM_SUCCESS，失败返回错误码
 */
[[nodiscard]] UTILS_API ErrorCode get_executable_directory(std::string& out);

[[nodiscard]] UTILS_API std::string get_executable_directory();

/**
 * @brief 获取当前进程ID
 *
 * @return ProcessId 当前进程ID。
 */
UTILS_API ProcessId get_curr_proc_id();

}  // namespace origin::process
#endif  // ORIGIN_PROCESS_PROCESS_H
