/**
 * @file formatter_base.hpp
 * @brief 日志格式化器基类。
 */
#ifndef ORIGIN_LOGGING_FORMATTERS_FORMATTER_BASE_HPP
#define ORIGIN_LOGGING_FORMATTERS_FORMATTER_BASE_HPP

#include <memory>
#include <string>

#include "origin/common/macros/compiler.h"

#include "origin/logging/detail/logging_api.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_msg.hpp"

namespace origin::logging {
/**
 * @brief 带 pImpl 的 formatter 基类。
 *
 * 公共头只暴露接口，具体格式化逻辑留在库内部；派生类的构造、`format` 和 `clone`
 * 都要求 `p_impl_` 非空，否则抛 `std::runtime_error("pImpl nullptr.")`。
 */
class LOGGING_API FormatterBase : public Formatter {
public:
    FormatterBase() = delete;
    ~FormatterBase() override;

    /**
     * @brief 接管 `p_impl_` 的所有权。
     *
     * @param p_impl 具体格式化实现，不能为空
     * @note `p_impl_` 为空时抛 `std::runtime_error("pImpl nullptr.")`
     */
    explicit FormatterBase(std::unique_ptr<Formatter> p_impl);

    /// @copydoc Formatter::format
    void format(const LogMsg& log_msg, std::string& content) override;

    /// @copydoc Formatter::clone
    [[nodiscard]] std::unique_ptr<Formatter> clone() const override;

protected:
    /**
     * @brief `p_impl_` 为空时抛 `std::runtime_error("pImpl nullptr.")`。
     *
     * 派生类在访问实现对象前调用，避免空指针解引用。
     */
    void throw_if_pimpl_null() const;

private:
#if COMPILER_MSVC
#pragma warning(push)
#pragma warning(disable : 4251)
#endif
    std::unique_ptr<Formatter> p_impl_;
#if COMPILER_MSVC
#pragma warning(pop)
#endif
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_FORMATTERS_FORMATTER_BASE_HPP
