/**
 * @file debug_logger_c.cpp
 * @brief debug_logger C 接口实现。
 */
#include "origin/common/debug/debug_logger_c.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>

#include "origin/common/debug/debug_logger.hpp"

namespace {
std::string va_list_to_string(const char* format, va_list args)
{
    va_list args_copy;

    va_copy(args_copy, args);
    const int len = vsnprintf(nullptr, 0, format, args_copy);
    va_end(args_copy);

    if (len < 0) {
        throw std::runtime_error("vsnprintf failed.");
    }

    std::string message(static_cast<uint32_t>(len), '\0');
    vsnprintf(message.data(), static_cast<uint32_t>(len) + 1, format, args);
    return message;
}
}  // namespace

// C ABI 仅做薄封装，转发到 C++ 主实现。
extern "C" {
bool origin_debug_logger_set_output(const OriginDebugOutput output,
                                    const char* const utf8_path,
                                    const bool overwrite)
{
    try {
        const std::string path = utf8_path != nullptr ? utf8_path : std::string{};
        return origin::debug::DebugLogger::instance().set_output(
            static_cast<origin::debug::Output>(output), path, overwrite);
    } catch (...) {
        return false;
    }
}

OriginDebugLevel origin_debug_logger_get_level(void)
{
    return static_cast<OriginDebugLevel>(origin::debug::DebugLogger::instance().get_level());
}

void origin_debug_logger_set_level(const OriginDebugLevel level)
{
    origin::debug::DebugLogger::instance().set_level(static_cast<origin::debug::Level>(level));
}

bool origin_debug_logger_should_log(const OriginDebugLevel level)
{
    return origin::debug::DebugLogger::instance().should_log(
        static_cast<origin::debug::Level>(level));
}

void origin_debug_logger_log(const char* file,
                             const int line,
                             const char* func,
                             const OriginDebugLevel level,
                             const char* format,
                             ...)
{
    // C ABI 边界不允许异常穿出；格式化失败时退回固定文本。
    try {
        const auto cpp_level = static_cast<origin::debug::Level>(level);
        auto& logger = origin::debug::DebugLogger::instance();
        if (!logger.should_log(cpp_level)) {
            return;
        }
        if (format == nullptr) {
            std::fputs("origin_debug_logger_log: format is nullptr\n", stderr);
            return;
        }

        va_list args;
        va_start(args, format);
        try {
            logger.log(file, line, func, cpp_level, va_list_to_string(format, args));
        } catch (...) {
            std::fputs("origin_debug_logger_log: failed to format or write log\n", stderr);
        }
        va_end(args);
    } catch (...) {
        std::fputs("origin_debug_logger_log: failed inside logger\n", stderr);
    }
}
}
