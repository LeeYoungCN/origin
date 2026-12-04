/**
 * @file pattern_formatter.hpp
 * @brief 日志 pattern 格式化器。
 */
#ifndef ORIGIN_LOGGING_FORMATTERS_PATTERN_FORMATTER_HPP
#define ORIGIN_LOGGING_FORMATTERS_PATTERN_FORMATTER_HPP

#include <string_view>

#include "origin/logging/detail/constants.h"
#include "origin/logging/detail/logging_api.h"
#include "origin/logging/formatters/formatter_base.hpp"

namespace origin::logging {
/**
 * @brief 按 pattern 渲染日志，pattern 里以 `%` 开头的占位符会被替换。
 *
 * | 占位符 | 含义 |
 * |---|---|
 * | `%d` | 日期时间（`yyyy-MM-dd HH:mm:ss.zzz`） |
 * | `%n` | logger 名称 |
 * | `%l` | 级别缩写，如 `I` |
 * | `%L` | 级别全名，如 `INFO` |
 * | `%s` | 源文件名 |
 * | `%g` | 源文件路径 |
 * | `%#` | 源文件行号 |
 * | `%!` | 函数名 |
 * | `%t` | 线程 ID |
 * | `%P` | 进程 ID |
 * | `%v` | 日志正文 |
 * | `%%` | 字面量 `%` |
 *
 * 未识别的 `%x` 原样输出为 `%x`；pattern 结尾单个 `%` 会被丢弃。
 * 默认格式为 `[时间戳][等级缩写][文件名:行号]: 日志内容`。
 */
class LOGGING_API PatternFormatter : public FormatterBase {
public:
    static constexpr const char* DEFAULT_PATTERN =
        PATTERN_FORMATTER_DEFAULT_PATTERN;  // 默认日志格式[时间戳][等级缩写][文件名:行号]: 日志内容

public:
    /// @brief 使用 DEFAULT_PATTERN 构造。
    PatternFormatter();
    ~PatternFormatter() override = default;

    /**
     * @brief 使用自定义 pattern 构造。
     *
     * @param pattern 非空 pattern，占位符见类注释
     * @note pattern 为空时抛 `std::invalid_argument("pattern is empty.")`
     */
    explicit PatternFormatter(std::string_view pattern);
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_FORMATTERS_PATTERN_FORMATTER_HPP
