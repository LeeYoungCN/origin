/**
 * @file formatter_base.cpp
 * @brief formatter_base 实现。
 */
#include "origin/logging/formatters/formatter_base.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "origin/logging/formatters/formatter.hpp"

namespace origin::logging {
FormatterBase::~FormatterBase() = default;

FormatterBase::FormatterBase(std::unique_ptr<Formatter> p_impl) : p_impl_(std::move(p_impl))
{
    throw_if_pimpl_null();
}

void FormatterBase::format(const LogMsg& log_msg, std::string& content)
{
    throw_if_pimpl_null();
    p_impl_->format(log_msg, content);
}

std::unique_ptr<Formatter> FormatterBase::clone() const
{
    throw_if_pimpl_null();
    return std::make_unique<FormatterBase>(p_impl_->clone());
}

void FormatterBase::throw_if_pimpl_null() const
{
    if (p_impl_ == nullptr) {
        throw std::runtime_error("pImpl nullptr.");
    }
}

}  // namespace origin::logging
