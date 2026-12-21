/**
 * @file pattern_formatter_impl.hpp
 * @brief Format log message by pattern.
 */
#ifndef ORIGIN_LOGGING_FORMATTERS_DETAIL_PATTERN_FORMATTER_IMPL_HPP
#define ORIGIN_LOGGING_FORMATTERS_DETAIL_PATTERN_FORMATTER_IMPL_HPP

#include <memory>
#include <string>
#include <string_view>

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_msg.hpp"

namespace origin::logging::detail {
/**
 * @brief Format log message by pattern.
 *
 * d: Date time;
 * n: Logger name;
 * l: Log level short name;
 * L: Log level full name;
 * s: File name;
 * g: File path;
 * #: Line number;
 * !: Function name;
 * t: Thread ID;
 * P: Process ID;
 * v: Log message;
 */
class PatternFormatterImpl : public Formatter {
public:
    PatternFormatterImpl() = default;
    ~PatternFormatterImpl() override = default;

    explicit PatternFormatterImpl(std::string_view pattern);

    void format(const LogMsg& log_msg, std::string& log_content) override;
    [[nodiscard]] std::unique_ptr<Formatter> clone() const override;

private:
    static void log_msg_to_content(char symbol, const LogMsg& log_msg, std::string& log_content);
    static void format_time(const LogMsg& log_msg, std::string& log_content);

    const std::string pattern_{PatternFormatter::kDefaultPattern};
};
}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_FORMATTERS_DETAIL_PATTERN_FORMATTER_IMPL_HPP
