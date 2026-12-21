/**
 * @file sink_base.hpp
 * @brief 日志 sink 基类。
 */
#ifndef ORIGIN_LOGGING_SINKS_BASE_SINK_HPP
#define ORIGIN_LOGGING_SINKS_BASE_SINK_HPP

#include <memory>
#include <string_view>

#include "origin/common/macros/compiler.h"

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
/**
 * @brief 带 pImpl 的 sink 基类。
 *
 * 公共头只暴露接口，具体写出逻辑在库内部实现；所有转发方法都要求 `p_impl_` 非空，
 * 否则抛 `std::runtime_error("pImpl nullptr.")`。
 */
class LOGGING_API SinkBase : public Sink {
public:
    SinkBase() = delete;
    ~SinkBase() override;

    /**
     * @brief 接管 `p_impl_` 的所有权。
     *
     * @param p_impl 具体 sink 实现，不能为空
     * @note `p_impl_` 为空时抛 `std::runtime_error("pImpl nullptr.")`
     */
    explicit SinkBase(std::unique_ptr<Sink> p_impl);

    /// @copydoc Sink::log
    void log(const LogMsg& log_msg) override;

    /// @copydoc Sink::flush
    void flush() override;

    /// @copydoc Sink::set_pattern
    void set_pattern(std::string_view pattern) override;

    /// @copydoc Sink::set_formatter
    void set_formatter(std::unique_ptr<Formatter> formatter) override;

    /// @copydoc Sink::should_log
    [[nodiscard]] bool should_log(LogLevel level) const override;

    /// @copydoc Sink::set_level
    void set_level(LogLevel level) override;

    /// @copydoc Sink::level
    [[nodiscard]] LogLevel level() const override;

    /// @copydoc Sink::param_string
    [[nodiscard]] std::string_view param_string() const override;

protected:
    /// @brief `p_impl_` 为空时抛 `std::runtime_error("pImpl nullptr.")`。
    void throw_if_pimpl_null() const;
#if COMPILER_MSVC
#pragma warning(push)
#pragma warning(disable : 4251)
#endif
    std::unique_ptr<Sink> p_impl_;
#if COMPILER_MSVC
#pragma warning(pop)
#endif
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_SINKS_BASE_SINK_HPP
