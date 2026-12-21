/**
 * @file sync_logger_impl.hpp
 * @brief sync_logger_impl 声明。
 */
#ifndef ORIGIN_LOGGING_LOGGERS_DETAIL_SYNC_LOGGER_IMPL_HPP
#define ORIGIN_LOGGING_LOGGERS_DETAIL_SYNC_LOGGER_IMPL_HPP

#include <memory>
#include <string_view>

#include "origin/logging/sinks/sink.hpp"

#include "loggers/detail/logger_impl_base.hpp"

namespace origin::logging::detail {
class SyncLoggerImpl : public LoggerImplBase {
public:
    SyncLoggerImpl() = delete;
    ~SyncLoggerImpl() override = default;

    SyncLoggerImpl(std::string_view name, const std::shared_ptr<Sink>& sink);

    template <typename It>
    // NOLINTNEXTLINE(performance-unnecessary-value-param): 迭代器按值传递更符合惯例
    SyncLoggerImpl(std::string_view name, It begin, It end) : LoggerImplBase(name, begin, end)
    {
    }

protected:
    void log_it(const LogMsg& log_msg) override;
    void flush_it() override;
};
}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_LOGGERS_DETAIL_SYNC_LOGGER_IMPL_HPP
