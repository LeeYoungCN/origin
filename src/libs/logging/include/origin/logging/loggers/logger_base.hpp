/**
 * @file logger_base.hpp
 * @brief logger 基类与 pImpl。
 */
#ifndef ORIGIN_LOGGING_LOGGERS_LOGGER_BASE_HPP
#define ORIGIN_LOGGING_LOGGERS_LOGGER_BASE_HPP
#include <memory>
#include <string_view>
#include <vector>

#include "origin/common/macros/compiler.h"

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
/**
 * @brief 带 pImpl 的 logger 基类。
 *
 * 公共头只暴露接口，具体写出逻辑在库内部实现；所有转发方法都要求 `p_impl_` 非空，
 * 否则抛 `std::runtime_error("pImpl nullptr.")`。
 */
class LOGGING_API LoggerBase : public Logger {
public:
    LoggerBase() = delete;

    /**
     * @brief 接管 `p_impl_` 的所有权。
     *
     * @param p_impl 具体 logger 实现，不能为空
     * @note `p_impl_` 为空时抛 `std::runtime_error("pImpl nullptr.")`
     */
    explicit LoggerBase(std::shared_ptr<Logger> p_impl);
    ~LoggerBase() override;

    /// @copydoc Logger::name
    [[nodiscard]] std::string_view name() const override;

    /// @copydoc Logger::sinks
    [[nodiscard]] const std::vector<std::shared_ptr<Sink>>& sinks() const override;

    /// @copydoc Logger::set_level
    void set_level(LogLevel level) override;

    /// @copydoc Logger::level
    [[nodiscard]] LogLevel level() const override;

    /// @copydoc Logger::should_log
    [[nodiscard]] bool should_log(LogLevel level) const override;

    /// @copydoc Logger::flush_on
    void flush_on(LogLevel level) override;

    /// @copydoc Logger::flush_level
    [[nodiscard]] LogLevel flush_level() const override;

    /// @copydoc Logger::should_flush
    [[nodiscard]] bool should_flush(LogLevel level) const override;

    /// @copydoc Logger::set_pattern
    void set_pattern(std::string_view pattern) const override;

    /// @copydoc Logger::set_formatter
    void set_formatter(const std::unique_ptr<Formatter>& formatter) const override;

    /// @copydoc Logger::flush
    void flush() override;

protected:
    /// @copydoc Logger::log_unchecked
    void log_unchecked(const LogSource& source, LogLevel level, std::string_view message) override;

    /// @brief `p_impl_` 为空时抛 `std::runtime_error("pImpl nullptr.")`。
    void throw_if_pimpl_null() const;
#if COMPILER_MSVC
#pragma warning(push)
#pragma warning(disable : 4251)
#endif
    std::shared_ptr<Logger> p_impl_;
#if COMPILER_MSVC
#pragma warning(pop)
#endif
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_LOGGERS_LOGGER_BASE_HPP
