/**
 * @file logger_base.cpp
 * @brief logger_base 实现。
 */
#include "origin/logging/loggers/logger_base.hpp"

#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/log_source.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/sinks/sink.hpp"

namespace origin::logging {
LoggerBase::LoggerBase(std::shared_ptr<Logger> p_impl) : p_impl_(std::move(p_impl))
{
    throw_if_pimpl_null();
    ORIGIN_DEBUG_DBG("Create logger. Name: \"{}\".", p_impl_->name());
}

LoggerBase::~LoggerBase()
{
    if (p_impl_ != nullptr) {
        ORIGIN_DEBUG_DBG("Release logger. Name: \"{}\".", p_impl_->name());
        p_impl_.reset();
    }
}

std::string_view LoggerBase::name() const
{
    throw_if_pimpl_null();
    return p_impl_->name();
}

const std::vector<std::shared_ptr<Sink>>& LoggerBase::sinks() const
{
    throw_if_pimpl_null();
    return p_impl_->sinks();
}

void LoggerBase::set_level(const LogLevel level)
{
    throw_if_pimpl_null();
    p_impl_->set_level(level);
}

LogLevel LoggerBase::level() const
{
    throw_if_pimpl_null();
    return p_impl_->level();
}
bool LoggerBase::should_log(const LogLevel level) const
{
    throw_if_pimpl_null();
    return p_impl_->should_log(level);
}

void LoggerBase::flush_on(const LogLevel level)
{
    throw_if_pimpl_null();
    p_impl_->flush_on(level);
}

LogLevel LoggerBase::flush_level() const
{
    throw_if_pimpl_null();
    return p_impl_->flush_level();
}

bool LoggerBase::should_flush(const LogLevel level) const
{
    throw_if_pimpl_null();
    return p_impl_->should_flush(level);
}

void LoggerBase::set_pattern(const std::string_view pattern) const
{
    throw_if_pimpl_null();
    p_impl_->set_pattern(pattern);
}

void LoggerBase::set_formatter(const std::unique_ptr<Formatter>& formatter) const
{
    throw_if_pimpl_null();
    p_impl_->set_formatter(formatter);
}

void LoggerBase::flush()
{
    throw_if_pimpl_null();
    p_impl_->flush();
}

void LoggerBase::log_unchecked(const LogSource& source,
                               const LogLevel level,
                               const std::string_view message)
{
    throw_if_pimpl_null();
    p_impl_->log_unchecked(source, level, message);
}

void LoggerBase::throw_if_pimpl_null() const
{
    if (p_impl_ == nullptr) {
        throw std::runtime_error("pImpl nullptr.");
    }
}

}  // namespace origin::logging
