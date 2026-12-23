/**
 * @file sink_base.cpp
 * @brief sink_base 实现。
 */
#include "origin/logging/sinks/sink_base.hpp"

#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
SinkBase::~SinkBase()
{
    if (p_impl_ == nullptr) {
        return;
    }
    ORIGIN_DEBUG_DBG("Release Sink. {}", p_impl_->param_string());
    p_impl_.reset();
}

SinkBase::SinkBase(std::unique_ptr<Sink> p_impl) : p_impl_(std::move(p_impl))
{
    throw_if_pimpl_null();
    ORIGIN_DEBUG_DBG("Create Sink. {}", p_impl_->param_string());
}

void SinkBase::log(const LogMsg& log_msg)
{
    throw_if_pimpl_null();
    p_impl_->log(log_msg);
}

void SinkBase::flush()
{
    throw_if_pimpl_null();
    p_impl_->flush();
}

void SinkBase::set_pattern(const std::string_view pattern)
{
    throw_if_pimpl_null();
    p_impl_->set_pattern(pattern);
}

void SinkBase::set_formatter(std::unique_ptr<Formatter> formatter)
{
    throw_if_pimpl_null();
    p_impl_->set_formatter(std::move(formatter));
}

bool SinkBase::should_log(const LogLevel level) const
{
    throw_if_pimpl_null();
    return p_impl_->should_log(level);
}

void SinkBase::set_level(const LogLevel level)
{
    throw_if_pimpl_null();
    return p_impl_->set_level(level);
}

LogLevel SinkBase::level() const
{
    throw_if_pimpl_null();
    return p_impl_->level();
}

std::string_view SinkBase::param_string() const
{
    throw_if_pimpl_null();
    return p_impl_->param_string();
}

void SinkBase::throw_if_pimpl_null() const
{
    if (p_impl_ == nullptr) {
        throw std::runtime_error("pImpl nullptr.");
    }
}

}  // namespace origin::logging
