/**
 * @file file_handle.hpp
 * @brief 内部文件打开与句柄封装。
 * @details 统一封装 C 文件接口：Windows 使用 _wfsopen 支持 UTF-8 路径，
 *          POSIX 使用 fopen；FileHandle 负责 RAII 关闭与基本读写操作。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_FILE_HANDLE_HPP
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_FILE_HANDLE_HPP

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string_view>

#include "origin/common/types/error_code_types.h"

namespace origin::filesystem::detail {

/**
 * @brief 流定位偏移基准。
 */
enum class SeekOrigin {
    Begin,    // SEEK_SET
    Current,  // SEEK_CUR
    End,      // SEEK_END
};

/**
 * @brief FILE* 的 RAII 封装。
 * @details 析构或 reset 时自动 fclose；支持移动、禁止拷贝。
 *          write / write_char / flush / close 失败时返回映射后的 ErrorCode。
 */
class FileHandle {
public:
    FileHandle() noexcept = default;
    ~FileHandle() noexcept;

    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;

    FileHandle(FileHandle&& other) noexcept;
    FileHandle& operator=(FileHandle&& other) noexcept;

    /**
     * @brief 以指定模式打开文件。
     * @param path 原生文件系统路径。
     * @param mode C 模式串（仅 ASCII，如 "rb"、"wb"、"ab"）。
     * @return 成功返回持有 FILE* 的句柄，失败返回空句柄并保留 errno。
     */
    [[nodiscard]] static FileHandle open(const std::filesystem::path& path,
                                         const char* mode) noexcept;

    [[nodiscard]] bool is_open() const noexcept;
    [[nodiscard]] std::FILE* get() const noexcept;
    [[nodiscard]] std::FILE* release() noexcept;
    void reset(std::FILE* fp = nullptr) noexcept;
    explicit operator bool() const noexcept;

    /**
     * @brief 获取当前流位置（字节偏移）。
     * @param out 成功时写入当前位置。
     * @return 成功返回 ERR_COMM_SUCCESS；未打开返回 ERR_FILESYS_FILE_NOT_OPEN；
     *         获取失败返回映射后的 IO 错误码。
     */
    [[nodiscard]] ErrorCode tell(std::uint64_t& out);

    /**
     * @brief 设置流位置。
     * @param offset 相对 origin 的字节偏移。
     * @param origin 偏移基准。
     * @return 成功返回 ERR_COMM_SUCCESS；未打开返回 ERR_FILESYS_FILE_NOT_OPEN；
     *         origin 非法返回 ERR_COMM_PARAM_INVALID；定位失败返回映射后的 IO 错误码。
     * @note 语义遵循 C 标准：成功会清除 EOF 标志；文本模式下偏移受限；
     *       以追加模式打开时，写入仍总是追加到文件末尾。
     */
    [[nodiscard]] ErrorCode seek(std::int64_t offset, SeekOrigin origin);

    /**
     * @brief 从当前位置读取最多 size 字节。
     * @param buffer 输出缓冲区。
     * @param size 缓冲区容量。
     * @param out_count 实际读取字节数；调用前无需初始化。
     * @return 成功（含读到 EOF）返回 ERR_COMM_SUCCESS；未打开返回 ERR_FILESYS_FILE_NOT_OPEN；
     *         读错误返回映射后的 IO 错误码（此时 out_count 为 0）。
     * @note 返回成功且 out_count < size 表示到达 EOF；调用方循环读到 out_count == 0 即可。
     */
    [[nodiscard]] ErrorCode read(void* buffer, std::size_t size, std::size_t& out_count);

    /**
     * @brief 写入全部数据。
     * @return 成功返回 ERR_COMM_SUCCESS；未打开返回 ERR_FILESYS_FILE_NOT_OPEN；
     *         写入不完整返回映射后的 IO 错误码。
     */
    [[nodiscard]] ErrorCode write(std::string_view data);

    /**
     * @brief 写入单个字符。
     * @return 成功返回 ERR_COMM_SUCCESS；未打开返回 ERR_FILESYS_FILE_NOT_OPEN；
     *         写入失败返回映射后的 IO 错误码。
     */
    [[nodiscard]] ErrorCode write_char(char ch);

    /**
     * @brief 刷新缓冲区。
     * @return 成功返回 ERR_COMM_SUCCESS；未打开返回 ERR_FILESYS_FILE_NOT_OPEN；
     *         刷新失败返回映射后的 IO 错误码。
     */
    [[nodiscard]] ErrorCode flush();

    /**
     * @brief 关闭文件并检查 fclose 返回值。
     * @return 成功或已关闭返回 ERR_COMM_SUCCESS；关闭失败返回映射后的 IO 错误码。
     */
    [[nodiscard]] ErrorCode close();

private:
    explicit FileHandle(std::FILE* fp) noexcept;
    std::FILE* fp_{nullptr};
};

/**
 * @brief 以指定模式打开文件。
 * @param path 原生文件系统路径。
 * @param mode C 模式串（仅 ASCII，如 "rb"、"wb"、"ab"）。
 * @return 成功返回持有 FILE* 的句柄，失败返回空句柄并保留 errno。
 */
[[nodiscard]] FileHandle open_file(const std::filesystem::path& path, const char* mode) noexcept;

}  // namespace origin::filesystem::detail

#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_NATIVE_FILE_HANDLE_HPP
