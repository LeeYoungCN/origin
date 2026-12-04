/**
 * @file log_level.hpp
 * @brief 日志级别枚举与 C 映射。
 */
#ifndef ORIGIN_LOGGING_LOG_LEVEL_HPP
#define ORIGIN_LOGGING_LOG_LEVEL_HPP

#include <cstdint>

#include "origin/logging/detail/constants.h"
#include "origin/logging/detail/logging_api.h"

namespace origin::logging {
/**
 * @enum LogLevel
 * @brief 日志级别枚举。
 *
 * 是否输出由 logger 当前级别（`set_level` / `Logger::set_level`）和编译期开关共同决定，
 * `OFF` 表示关闭该 logger 的全部日志。级别顺序即严重程度顺序：Trace < Debug < Info <
 * Warn < Error < Fatal < Off
 */
enum class LogLevel : uint32_t {
    Trace = LOG_LEVEL_VALUE_TRACE,  // 跟踪信息(最详细的日志级别，适用于非常细粒度的调试信息)
    Debug = LOG_LEVEL_VALUE_DEBUG,  // 调试信息(仅开发/测试环境使用，包含详细调试数据)
    Info = LOG_LEVEL_VALUE_INFO,    // 一般信息(正常运行时的流程性信息，如服务启动成功)
    Warn = LOG_LEVEL_VALUE_WARN,    // 警告信息(不影响主流程但需关注的异常，如配置项缺失使用默认值)
    Error = LOG_LEVEL_VALUE_ERROR,  // 错误信息(功能异常但不导致程序退出，如单次接口调用失败)
    Fatal = LOG_LEVEL_VALUE_FATAL,  // 致命错误(导致程序无法继续运行的严重异常)
    Off = LOG_LEVEL_VALUE_OFF       // 关闭日志功能
};

/**
 * @brief 取日志级别的完整名称，例如 `INFO`。
 *
 * @param level 日志级别
 * @return 指向静态字符串的指针，不需要释放
 * @note 传入枚举范围之外的值会抛 `std::out_of_range`（内部用 `unordered_map::at` 查表）
 */
LOGGING_API const char* log_level_full_name(LogLevel level);

/**
 * @brief 取日志级别的缩写，例如 `I`；pattern formatter 的 `%l` 使用该缩写。
 *
 * @param level 日志级别
 * @return 指向静态字符串的指针，不需要释放
 * @note 传入枚举范围之外的值会抛 `std::out_of_range`
 */
LOGGING_API const char* log_level_abbr_name(LogLevel level);
}  // namespace origin::logging

#endif  // ORIGIN_LOGGING_LOG_LEVEL_HPP
