/**
 * @file file_writer.h
 * @brief 文件写入器。
 */
#ifndef ORIGIN_FILESYSTEM_FILE_WRITER_H
#define ORIGIN_FILESYSTEM_FILE_WRITER_H

#include <memory>
#include <string>
#include <string_view>

#include "origin/common/macros/warnings.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "origin/utils/utils_api.h"

namespace origin::filesystem {
namespace detail {
class FileWriterImpl;
}  // namespace detail

class UTILS_API FileWriter {
public:
    FileWriter() = delete;
    /**
     * @brief 构造并打开文件。
     * @param file UTF-8 路径；相对路径按当前工作目录解析为绝对路径。
     * @param overwrite true 截断，false 追加。
     * @throws std::invalid_argument 路径为空或非法 UTF-8。
     * @throws std::runtime_error 创建父目录或打开文件失败。
     * @details 构造时先校验并规范化为绝对路径，再转换为本机路径用于打开文件；之后 reopen()
     * 使用该固定路径。
     */
    explicit FileWriter(std::string_view file, bool overwrite = true);
    ~FileWriter();

    /**
     * @brief 重新打开文件。
     *
     * 先 best-effort 关闭当前句柄；关闭失败只记录，不阻止重开。
     * 旧文件最后一段数据可能未落盘；返回值由新文件的打开结果决定。
     * 不会创建父目录。
     */
    [[nodiscard]] ErrorCode reopen(bool overwrite = true);
    /**
     * @brief 释放文件句柄，不显式 flush。
     *
     * 需要区分“写缓冲失败”和“关闭失败”时，先调用 flush() 并检查返回值，再调用 close()。
     * close() 返回错误表示关闭过程不干净或数据可能未落盘；对象不应继续写入，
     * 需要继续写时用 reopen()。close() 可重复调用。
     */
    [[nodiscard]] ErrorCode close();
    [[nodiscard]] ErrorCode write(std::string_view str);
    /**
     * @brief 写入一行，追加一个 '\n'。
     *
     * 文件以 binary 模式打开，不做平台换行转换；Windows 下写入的同样是 LF。
     */
    [[nodiscard]] ErrorCode write_line(std::string_view str);
    /**
     * @brief 刷新写缓冲，文件保持打开。
     * @return 失败时数据未落盘，但文件仍可用，可重试。
     */
    [[nodiscard]] ErrorCode flush();

    [[nodiscard]] FileSize size() const;
    [[nodiscard]] std::string filename_stem() const;
    [[nodiscard]] std::string filename() const;
    [[nodiscard]] std::string directory() const;
    /**
     * @brief 返回构造时规范化后的绝对路径（UTF-8）。
     */
    [[nodiscard]] std::string full_path() const;
    [[nodiscard]] std::string extension() const;

private:
    ORIGIN_WARNINGS_PUSH
    ORIGIN_WARNINGS_DISABLE_4251
    std::unique_ptr<detail::FileWriterImpl> p_impl_;
    ORIGIN_WARNINGS_POP
};

}  // namespace origin::filesystem

#endif  // ORIGIN_FILESYSTEM_FILE_WRITER_H
