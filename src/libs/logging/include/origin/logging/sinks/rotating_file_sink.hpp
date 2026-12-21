/**
 * @file rotating_file_sink.hpp
 * @brief 按大小轮转的文件 sink。
 */
#ifndef ORIGIN_LOGGING_SINKS_ROTATING_FILE_SINK_HPP
#define ORIGIN_LOGGING_SINKS_ROTATING_FILE_SINK_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "origin/logging/detail/constants.h"
#include "origin/logging/detail/logging_api.h"
#include "origin/logging/sinks/sink_base.hpp"

namespace origin::logging {
/**
 * @brief 按文件大小滚动的文件 sink。
 *
 * 文件名形如 `<stem>.<index><ext>`，index 在 [1, 20000] 内循环复用；
 * 单文件超过 `max_file_size` 字节时切换到下一个 index，并删除超出数量的最旧文件。
 * 默认单文件 10MB、保留 100 个文件。
 */
class LOGGING_API RotatingFileSink : public SinkBase {
public:
    static constexpr uint32_t DEFAULT_MAX_FILE_SIZE =
        ROTATING_FILE_SINK_DEFAULT_MAX_FILE_SIZE;  // 默认日志文件大小10MB
    static constexpr uint32_t DEFAULT_MAX_FILES =
        ROTATING_FILE_SINK_DEFAULT_MAX_FILES;  // 默认最大保留100个日志文件
    static constexpr uint32_t MAX_FILES = ROTATING_FILE_SINK_MAX_FILES;  // 最大保留2000个日志文件
    static constexpr uint32_t MIN_INDEX =
        ROTATING_FILE_SINK_MIN_INDEX;  // 日志文件索引号 [1, 20000]
    static constexpr uint32_t MAX_INDEX =
        ROTATING_FILE_SINK_MAX_INDEX;  // 日志文件索引号 [1, 20000]

    /**
     * @brief 使用平台默认日志文件、默认大小与保留数量构造。
     *
     * @note 默认路径解析失败抛 `std::runtime_error`
     */
    RotatingFileSink();
    ~RotatingFileSink() override = default;

    /**
     * @brief 使用指定基准文件与默认大小/保留数量构造。
     *
     * @param file 基准文件路径（UTF-8），实际文件名会追加索引后缀
     * @param rotate_on_open true 时构造后立即切换到新文件，不写当前文件
     */
    explicit RotatingFileSink(std::string_view file, bool rotate_on_open = false);

    /**
     * @brief 使用指定基准文件、单文件大小与保留数量构造。
     *
     * @param file 基准文件路径（UTF-8）
     * @param max_file_size 单文件最大字节数，不能为 0
     * @param max_files 最多保留的日志文件数，取值 [1, MAX_FILES]
     * @param rotate_on_open true 时构造后立即切换到新文件
     * @note `max_file_size == 0` 抛 `std::invalid_argument`；max_files 越界抛
     * `std::out_of_range`
     */
    RotatingFileSink(std::string_view file,
                     uint32_t max_file_size,
                     uint32_t max_files,
                     bool rotate_on_open = false);

    /// @brief 返回基准文件（不含索引后缀）的绝对路径。
    [[nodiscard]] std::string file() const;

    /// @brief 返回当前目录下的日志文件列表，按修改时间从旧到新排序。
    [[nodiscard]] std::vector<std::string> get_file_list() const;

    /**
     * @brief 设置单文件最大字节数。
     *
     * @param max_file_size 新的上限；为 0 时只记错误日志，不生效
     */
    void set_max_file_size(uint32_t max_file_size) const;

    /// @brief 返回当前单文件最大字节数。
    [[nodiscard]] uint32_t max_file_size() const;

    /**
     * @brief 设置保留文件数。
     *
     * @param max_files 保留数量；超过 `MAX_FILES` 时只记错误日志，不生效
     */
    void set_max_files(uint32_t max_files) const;

    /// @brief 返回当前保留文件数。
    [[nodiscard]] uint32_t max_files() const;
};
}  // namespace origin::logging
#endif  // ORIGIN_LOGGING_SINKS_ROTATING_FILE_SINK_HPP
