#ifndef ORIGIN_FILESYSTEM_FILE_WRITER_H
#define ORIGIN_FILESYSTEM_FILE_WRITER_H

#include <memory>
#include <string>
#include <string_view>

#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

namespace origin::filesystem {
class FileWriterImpl;
class FileWriter {
public:
    FileWriter() = delete;
    /**
     * @brief 构造并打开文件。
     * @param file UTF-8 路径。
     * @param overwrite true 截断，false 追加。
     * @throws std::invalid_argument 路径为空或非法。
     * @throws std::runtime_error 创建目录或打开文件失败。
     */
    explicit FileWriter(std::string_view file, bool overwrite = true);
    ~FileWriter();

    [[nodiscard]] ErrorCode reopen(bool overwrite = true);
    [[nodiscard]] ErrorCode close();
    [[nodiscard]] ErrorCode write(std::string_view str);
    [[nodiscard]] ErrorCode write_line(std::string_view str);
    [[nodiscard]] ErrorCode flush();

    [[nodiscard]] FileSize size() const;
    [[nodiscard]] std::string filename_stem() const;
    [[nodiscard]] std::string filename() const;
    [[nodiscard]] std::string directory() const;
    [[nodiscard]] std::string full_path() const;
    [[nodiscard]] std::string extension() const;

private:
    std::unique_ptr<FileWriterImpl> _pimpl;
};

}  // namespace origin::filesystem

#endif  // ORIGIN_FILESYSTEM_FILE_WRITER_H
