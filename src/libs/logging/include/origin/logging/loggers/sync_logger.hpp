/**
 * @file sync_logger.hpp
 * @brief 同步 logger 实现。
 */
#ifndef ORIGIN_LOGGING_LOGGERS_SYNC_LOGGER_HPP
#define ORIGIN_LOGGING_LOGGERS_SYNC_LOGGER_HPP

#include <initializer_list>
#include <memory>
#include <string_view>
#include <vector>

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/loggers/logger_base.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
/**
 * @brief 同步 logger：`log()` 在调用线程上依次写入所有 sink。
 *
 * 返回时日志已经交给 sink（是否已落盘取决于 sink 是否缓冲）。
 * 不同线程之间的日志顺序不做保证，但同一 sink 内部由 sink 自身的锁保证互斥。
 */
class LOGGING_API SyncLogger : public LoggerBase {
public:
    SyncLogger() = delete;
    ~SyncLogger() override = default;

    /**
     * @brief 用单个 sink 构造。
     *
     * @param name logger 名称，不能为空
     * @param sink 目标 sink，不能为空
     * @note 名称/ sink 非法时抛 `std::invalid_argument`
     */
    SyncLogger(std::string_view name, const std::shared_ptr<Sink>& sink);

    /**
     * @brief 用多个 sink 构造。
     *
     * @param name logger 名称，不能为空
     * @param sinks 目标 sink 列表；为空或含空指针时抛 `std::invalid_argument`
     */
    SyncLogger(std::string_view name, const std::vector<std::shared_ptr<Sink>>& sinks);

    /**
     * @brief 用初始化列表形式的多个 sink 构造。
     *
     * @param name logger 名称，不能为空
     * @param sinks 目标 sink 列表；为空或含空指针时抛 `std::invalid_argument`
     */
    SyncLogger(std::string_view name, const std::initializer_list<std::shared_ptr<Sink>>& sinks);
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_LOGGERS_SYNC_LOGGER_HPP
