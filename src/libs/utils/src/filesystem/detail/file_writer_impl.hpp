/**
 * @file file_writer_impl.hpp
 * @brief file_writer_impl 声明。
 */
#ifndef ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_WRITER_IMPL_H
#define ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_WRITER_IMPL_H
#include <filesystem>
#include <mutex>
#include <string>
#include <string_view>

#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/native/file_handle.hpp"

namespace origin::filesystem::detail {

class FileWriterImpl {
public:
    FileWriterImpl() = delete;
    explicit FileWriterImpl(std::string_view file, bool overwrite = true);
    ~FileWriterImpl() = default;

    ErrorCode reopen(bool overwrite = true);
    [[nodiscard]] ErrorCode close();
    ErrorCode write(std::string_view str);
    ErrorCode write_line(std::string_view str);
    ErrorCode flush();

    [[nodiscard]] FileSize size() const;
    [[nodiscard]] std::string filename_stem() const;
    [[nodiscard]] std::string filename() const;
    [[nodiscard]] std::string directory() const;
    [[nodiscard]] std::string full_path() const;
    [[nodiscard]] std::string extension() const;

private:
    ErrorCode open_it(bool overwrite);
    ErrorCode close_it();
    [[nodiscard]] FileSize get_file_size_it() const;
    ErrorCode write_it(std::string_view str);

private:
    std::string file_;               // 规范化后的绝对 UTF-8 路径
    std::filesystem::path fs_file_;  // file_ 对应的原生路径，用于打开文件
    FileHandle stream_;
    FileSize curr_size_{0};
    mutable std::mutex mtx_;
};
}  // namespace origin::filesystem::detail
#endif  // ORIGIN_UTILS_FILESYSTEM_DETAIL_FILE_WRITER_IMPL_H
