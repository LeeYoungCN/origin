/**
 * @file filesystem_types.h
 * @brief 文件系统类型。
 */
#pragma once

#ifndef COMMON_TYPES_FILESYSTEM_TYPES_H
#define COMMON_TYPES_FILESYSTEM_TYPES_H
#include <cstddef>
#include <string>
#include <string_view>

#include "origin/common/types/date_time_types.h"

enum class PathType {
    Nonexistent,  // 不存在
    File,         // 是文件
    Directory     // 是文件夹
};

/**
 * @brief 文件大小类型，以字节为单位
 */
typedef size_t FileSize;

/**
 * @brief 文件/目录条目类型枚举
 */
enum class EntryType {
    NONEXISTENT = 0,   // 路径不存在
    FILE,              // 普通文件
    DIRECTORY,         // 目录
    SYMBOL_LINK,       // 符号链接
    CHARACTER_DEVICE,  // 字符设备
    BLOCK_DEVICE,      // 块设备
    FIFO,              // 管道(FIFO)
    SOCKET,            // 套接字
    UNKNOWN            // 未知类型
};
/**
 * @brief 文件权限枚举，跨平台统一封装
 */
enum class Permission {
    None = 0,                     ///< 无权限
    Read = 1 << 0,                ///< 读权限
    Write = 1 << 1,               ///< 写权限
    Execute = 1 << 2,             ///< 执行权限
    ReadWrite = Read | Write,     ///< 读写权限
    All = Read | Write | Execute  ///< 全部权限
};

/**
 * @brief 文件属性枚举
 */
enum class FileAttribute {
    None = 0,           ///< 无特殊属性
    Hidden = 1 << 0,    ///< 隐藏属性
    Readonly = 1 << 1,  ///< 只读属性
    System = 1 << 2     ///< 系统文件属性（仅Windows有效）
};

/**
 * @brief 文件信息结构体，包含文件的元数据
 */
struct FileInfo {
    std::string path;        ///< 传入的路径（与 get_file_info 的 path 参数一致）
    FileSize size;           ///< 文件大小（字节）
    EntryType type;          ///< 条目类型（文件/目录等）
    TimestampMs modifyTime;  ///< 最后修改时间戳（Unix 纪元基准，毫秒）
};

namespace origin::filesystem {

/**
 * @brief 获取 EntryType 的显示名称。
 * @param type 条目类型。
 * @return 静态存储的显示名，用于日志等场景；未知类型返回 "Unknown"。
 */
[[nodiscard]] constexpr std::string_view get_entry_type_name(EntryType type) noexcept
{
    switch (type) {
        case EntryType::NONEXISTENT:
            return "Nonexistent";
        case EntryType::FILE:
            return "File";
        case EntryType::DIRECTORY:
            return "Directory";
        case EntryType::SYMBOL_LINK:
            return "Symbol link";
        case EntryType::BLOCK_DEVICE:
            return "Block device";
        case EntryType::CHARACTER_DEVICE:
            return "Character device";
        case EntryType::FIFO:
            return "FIFO";
        case EntryType::SOCKET:
            return "Socket";
        case EntryType::UNKNOWN:
        default:
            return "Unknown";
    }
}

}  // namespace origin::filesystem

#endif  // COMMON_TYPES_FILESYSTEM_TYPES_H
