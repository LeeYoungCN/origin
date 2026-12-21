/**
 * @file async_logger_impl.hpp
 * @brief async_logger_impl 声明。
 */
#ifndef ORIGIN_LOGGING_LOGGERS_DETAIL_ASYNC_LOGGER_IMPL_HPP
#define ORIGIN_LOGGING_LOGGERS_DETAIL_ASYNC_LOGGER_IMPL_HPP

#include <memory>
#include <string_view>

#include "origin/logging/log_msg.hpp"
#include "origin/logging/sinks/sink.hpp"

#include "detail/registry.hpp"
#include "loggers/detail/logger_impl_base.hpp"
#include "task_pool.hpp"

namespace origin::logging::detail {
class AsyncLoggerImpl : public LoggerImplBase,
                        public std::enable_shared_from_this<AsyncLoggerImpl> {
public:
    AsyncLoggerImpl() = delete;
    ~AsyncLoggerImpl() override = default;

    AsyncLoggerImpl(std::string_view name, const std::shared_ptr<Sink>& sink);

    template <typename It>
    AsyncLoggerImpl(std::string_view name, It begin, It end)
        // NOLINTNEXTLINE(performance-unnecessary-value-param): 迭代器按值传递更符合惯例
        : LoggerImplBase(name, begin, end), task_pool_(REGISTRY.root_task_pool())
    {
        throw_if_task_pool_invalid(true);
    }

    AsyncLoggerImpl(std::string_view name,
                    const std::shared_ptr<Sink>& sink,
                    const std::weak_ptr<TaskPool>& pool);

    template <typename It>
    AsyncLoggerImpl(std::string_view name, It begin, It end, const std::weak_ptr<TaskPool>& pool)
        // NOLINTNEXTLINE(performance-unnecessary-value-param): 迭代器按值传递更符合惯例
        : LoggerImplBase(name, begin, end), task_pool_(pool)
    {
        throw_if_task_pool_invalid(false);
    }

protected:
    void log_it(const LogMsg& log_msg) override;
    void flush_it() override;
    void throw_if_task_pool_invalid(bool use_root);

private:
    std::weak_ptr<TaskPool> task_pool_;
};
}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_LOGGERS_DETAIL_ASYNC_LOGGER_IMPL_HPP
