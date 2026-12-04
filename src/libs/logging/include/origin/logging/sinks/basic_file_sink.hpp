/**
 * @file basic_file_sink.hpp
 * @brief 基础文件 sink。
 */
#ifndef ORIGIN_LOGGING_SINKS_BASIC_FILE_SINK_HPP
#define ORIGIN_LOGGING_SINKS_BASIC_FILE_SINK_HPP

#include <string>
#include <string_view>

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/sinks/sink_base.hpp"

namespace origin::logging {
/**
 * @brief 把所有日志写进同一个文件的 sink。
 *
 * 不滚动、不清理。文件在构造时打开并一直持有，`log()` 逐行追加。
 */
class LOGGING_API BasicFileSink : public SinkBase {
public:
    /**
     * @brief 使用平台默认日志文件构造。
     *
     * 由 `get_default_log_file("log")` 解析路径，并以覆盖模式打开。
     *
     * @note 路径解析失败抛 `std::runtime_error`，打开文件失败抛 `std::runtime_error`
     */
    BasicFileSink();
    ~BasicFileSink() override = default;

    /**
     * @brief 使用指定文件构造。
     *
     * @param file 日志文件路径（UTF-8）；目录不存在或无法打开时构造失败
     * @param overwrite true 覆盖已有内容，false 追加
     * @note 路径无法解析时抛 `std::invalid_argument`，打开文件失败抛 `std::runtime_error`
     */
    explicit BasicFileSink(std::string_view file, bool overwrite = true);

    /// @brief 返回解析后的日志文件绝对路径。
    [[nodiscard]] std::string file() const;
};

}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_SINKS_BASIC_FILE_SINK_HPP
