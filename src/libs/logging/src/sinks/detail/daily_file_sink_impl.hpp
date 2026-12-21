/**
 * @file daily_file_sink_impl.hpp
 * @brief 按照日期滚动日志。
 */

#ifndef ORIGIN_LOGGING_SINKS_DETAIL_DAILY_FILE_SINK_IMPL_HPP
#define ORIGIN_LOGGING_SINKS_DETAIL_DAILY_FILE_SINK_IMPL_HPP
#include <cstdint>
#include <string>
#include <string_view>

#include "origin/common/types/date_time_types.h"

#include "origin/logging/log_msg.hpp"

#include "sinks/detail/rotating_file_sink_impl_base.hpp"

namespace origin::logging::detail {
/**
 * @brief: 按照日期滚动日志。
 */
class DailyFileSinkImpl : public RotatingFileSinkImplBase {
public:
    DailyFileSinkImpl();
    explicit DailyFileSinkImpl(std::string_view file, bool overwrite = false);
    DailyFileSinkImpl(std::string_view file,
                      uint32_t hour,
                      uint32_t minute,
                      bool overwrite = false);
    DailyFileSinkImpl(std::string_view file,
                      uint32_t hour,
                      uint32_t minute,
                      uint32_t max_files,
                      bool overwrite = false);
    ~DailyFileSinkImpl() override = default;

    void set_max_files(uint32_t max_files);
    [[nodiscard]] uint32_t max_files() const;

protected:
    void log_it(const LogMsg& log_msg) override;
    void init_file_queue() override;

private:
    TimestampMs parse_log_timestamp(std::string_view filename);
    std::string calc_log_file(TimestampMs time);

private:
    uint32_t hour_{0};
    uint32_t minute_{0};

    TimestampMs file_time_{0};
    TimestampMs rotate_time_{0};
};

}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_SINKS_DETAIL_DAILY_FILE_SINK_IMPL_HPP
