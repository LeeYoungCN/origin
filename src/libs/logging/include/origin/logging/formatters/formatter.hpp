/**
 * @file formatter.hpp
 * @brief 日志格式化器接口。
 */
#ifndef ORIGIN_LOGGING_FORMATTERS_FORMATTER_HPP
#define ORIGIN_LOGGING_FORMATTERS_FORMATTER_HPP

#include <memory>
#include <string>

#include "origin/logging/detail/logging_api.h"

namespace origin::logging {
struct LogMsg;
/**
 * @brief 日志格式化器接口：把一条 `LogMsg` 渲染成写入 sink 的文本。
 *
 * 必须支持 `clone`，因为 formatter 会被 sink 复制或按 logger 共享。
 * 接口本身不提供同步，线程安全由使用方（sink 的写锁）保证。
 */
class LOGGING_API Formatter {
public:
    Formatter() = default;
    virtual ~Formatter() = default;

    /**
     * @brief 把格式化结果追加到 `content` 末尾。
     *
     * @param log_msg 待格式化的日志
     * @param content 输出缓冲；实现只追加，不清空，是否重置由调用方决定
     */
    virtual void format(const LogMsg& log_msg, std::string& content) = 0;

    /**
     * @brief 深拷贝自身，返回独立实例。
     *
     * @return 新的 formatter，所有权归调用方
     */
    [[nodiscard]] virtual std::unique_ptr<Formatter> clone() const = 0;
};
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_FORMATTERS_FORMATTER_HPP
