/**
 * @file filesystem_constants.h
 * @brief 文件系统相关常量。
 */
#pragma once
#ifndef COMMON_CONSTANTS_FILESYSTEM_CONSTANTS_H
#define COMMON_CONSTANTS_FILESYSTEM_CONSTANTS_H

#include <cstddef>

#include "origin/common/macros/compiler.h"

namespace origin::filesystem {
/**
 * @brief 路径长度常量（跨平台自动适配）
 */
#if OS_WINDOWS
[[maybe_unused]] constexpr size_t kMaxPathStd = 260;     ///< Windows标准路径最大长度（含终止符）
[[maybe_unused]] constexpr size_t kMaxPathLong = 32767;  ///< Windows长路径最大长度（启用后）
#else
[[maybe_unused]] constexpr size_t kMaxPathStd = 4096;    ///< Unix系统标准路径最大长度
[[maybe_unused]] constexpr size_t kMaxPathLong = 65536;  ///< Unix系统扩展路径长度
#endif

/**
 * @brief 文件名最大长度（不含路径部分）
 */
#if OS_WINDOWS
[[maybe_unused]] constexpr size_t kMaxFilename = 256;  ///< Windows文件名长度限制
#else
[[maybe_unused]] constexpr size_t kMaxFilename = 255;  ///< Unix文件名长度限制
#endif

/**
 * @brief 路径分隔符（平台相关）
 */
#if OS_WINDOWS
[[maybe_unused]] constexpr const char* kPathSep = "\\";    ///< Windows系统路径分隔符
[[maybe_unused]] constexpr const char* kAltPathSep = "/";  ///< Windows兼容的替代分隔符
#else
[[maybe_unused]] constexpr const char* kPathSep = "/";    ///< Unix系统路径分隔符
[[maybe_unused]] constexpr const char* kAltPathSep = "";  ///< 无替代分隔符
#endif

// 平台文本模式下的换行长度（Windows CRLF=2，其他 LF=1）。
// 注意：FileWriter 以 binary 模式写入，换行恒为 1 字节，不适用此常量。
#if OS_WINDOWS
[[maybe_unused]] constexpr size_t kLfLength = 2;
#else
[[maybe_unused]] constexpr size_t kLfLength = 1;
#endif

[[maybe_unused]] constexpr unsigned int kFileOpenIntervalMs = 10;

}  // namespace origin::filesystem

#endif  // COMMON_CONSTANTS_FILESYSTEM_CONSTANTS_H
