/**
 * @file daily_file_sink.hpp
 * @brief 按天轮转的文件 sink。
 */
#ifndef ORIGIN_LOGGING_SINKS_DAILY_FILE_SINK_HPP
#define ORIGIN_LOGGING_SINKS_DAILY_FILE_SINK_HPP
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "origin/logging/detail/constants.h"
#include "origin/logging/detail/logging_api.h"
#include "origin/logging/sinks/sink_base.hpp"

namespace origin::logging {
/**
 * @brief 按天滚动的文件 sink。
 *
 * 当前文件名为 `<stem>.<yyyyMMdd><ext>`；到达滚动时间点或日期变化后切换到新的一天，
 * 并删除超出保留数量的最旧文件。默认每天 00:00 滚动、保留 30 个文件。
 */
class LOGGING_API DailyFileSink : public SinkBase {
public:
    static constexpr uint32_t DEFAULT_ROTATION_HOUR =
        DAILY_FILE_SINK_DEFAULT_ROTATION_HOUR;  // 默认滚动时间每天00:00
    static constexpr uint32_t DEFAULT_ROTATION_MINUTE =
        DAILY_FILE_SINK_DEFAULT_ROTATION_MINUTE;  // 默认滚动时间每天00:00
    static constexpr uint32_t DEFAULT_MAX_FILES =
        DAILY_FILE_SINK_DEFAULT_MAX_FILES;                            // 默认最大保留30天日志文件
    static constexpr uint32_t MAX_FILES = DAILY_FILE_SINK_MAX_FILES;  // 最大保留20000个日志文件

public:
    /**
     * @brief 使用平台默认日志文件、默认滚动时间与保留数量构造。
     *
     * 默认 `hour = 0`、`minute = 0`、`max_files = 30`，追加模式。
     *
     * @note 默认路径解析失败抛 `std::runtime_error`
     */
    DailyFileSink();

    /**
     * @brief 使用指定基准文件与默认滚动参数构造。
     *
     * @param file 基准文件路径（UTF-8），实际文件名会追加日期后缀
     * @param overwrite true 覆盖当天已有内容，false 追加
     */
    explicit DailyFileSink(std::string_view file, bool overwrite = false);

    /**
     * @brief 使用指定基准文件与滚动时间构造。
     *
     * @param file 基准文件路径（UTF-8）
     * @param hour 每日滚动小时，取值 [0, 23]
     * @param minute 每日滚动分钟，取值 [0, 59]
     * @param overwrite true 覆盖当天已有内容，false 追加
     * @note 文件为空抛 `std::invalid_argument`；hour/minute 越界抛 `std::out_of_range`
     */
    DailyFileSink(std::string_view file, uint32_t hour, uint32_t minute, bool overwrite = false);

    /**
     * @brief 使用指定基准文件、滚动时间与保留数量构造。
     *
     * @param file 基准文件路径（UTF-8）
     * @param hour 每日滚动小时，取值 [0, 23]
     * @param minute 每日滚动分钟，取值 [0, 59]
     * @param max_files 最多保留的日志文件数，取值 [1, MAX_FILES]
     * @param overwrite true 覆盖当天已有内容，false 追加
     * @note 文件为空抛 `std::invalid_argument`；hour/minute/max_files 越界抛
     * `std::out_of_range`
     */
    DailyFileSink(std::string_view file,
                  uint32_t hour,
                  uint32_t minute,
                  uint32_t max_files,
                  bool overwrite = false);
    ~DailyFileSink() override = default;

    /// @brief 返回基准文件（不含日期后缀）的绝对路径。
    [[nodiscard]] std::string file() const;

    /// @brief 返回当前目录下的日志文件列表，按日期从旧到新排序。
    [[nodiscard]] std::vector<std::string> get_file_list() const;

    /**
     * @brief 设置保留文件数。
     *
     * @param max_files 保留数量
     * @note 超过 `MAX_FILES` 时只记错误日志，不抛异常，也不生效
     */
    void set_max_files(uint32_t max_files);

    /// @brief 返回当前保留文件数。
    [[nodiscard]] uint32_t max_files() const;
};

}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_SINKS_DAILY_FILE_SINK_HPP
