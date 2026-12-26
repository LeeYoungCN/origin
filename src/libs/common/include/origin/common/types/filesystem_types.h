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

/**
 * @brief 路径存在性分类（只区分不存在、普通文件与目录）。
 */
enum class PathType {
    Nonexistent,  ///< 路径不存在
    File,         ///< 普通文件
    Directory     ///< 目录
};

/**
 * @brief 文件大小类型，以字节为单位
 */
typedef size_t FileSize;

/**
 * @brief 文件/目录条目类型枚举，对应 `std::filesystem::file_type`。
 */
enum class EntryType {
    Nonexistent = 0,  ///< 路径不存在（含路径中间段不是目录）
    File,             ///< 普通文件
    Directory,        ///< 目录
    SymbolLink,       ///< 符号链接（不跟随链接目标）
    CharacterDevice,  ///< 字符设备
    BlockDevice,      ///< 块设备
    Fifo,             ///< 命名管道（FIFO）
    Socket,           ///< 套接字
    Unknown,          ///< 未知类型（无法解析的具体类型）
    None              ///< 类型未确定（对应 `std::filesystem::file_type::none`）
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
    std::string path;         ///< 传入的路径（与 get_file_info 的 path 参数一致）
    FileSize size;            ///< 文件大小（字节）
    EntryType type;           ///< 条目类型（文件/目录等）
    TimestampMs modify_time;  ///< 最后修改时间戳（Unix 纪元基准，毫秒）
};

namespace origin::filesystem {

/**
 * @brief 获取 EntryType 的显示名称。
 * @param type 条目类型。
 * @return 静态存储的英文显示名（如 "Nonexistent"、"File"、"Symbol link"），用于日志等场景；
 *         `EntryType::None` 返回 "None"，未知或越界值返回 "Unknown"。
 */
[[nodiscard]] constexpr std::string_view get_entry_type_name(EntryType type) noexcept
{
    switch (type) {
        case EntryType::Nonexistent:
            return "Nonexistent";
        case EntryType::File:
            return "File";
        case EntryType::Directory:
            return "Directory";
        case EntryType::SymbolLink:
            return "Symbol link";
        case EntryType::CharacterDevice:
            return "Character device";
        case EntryType::BlockDevice:
            return "Block device";
        case EntryType::Fifo:
            return "FIFO";
        case EntryType::Socket:
            return "Socket";
        case EntryType::Unknown:
            return "Unknown";
        case EntryType::None:
            return "None";
        default:
            return "Unknown";
    }
}

}  // namespace origin::filesystem

#endif  // COMMON_TYPES_FILESYSTEM_TYPES_H
