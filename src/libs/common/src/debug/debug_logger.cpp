/**
 * @file debug_logger.cpp
 * @brief debug_logger 实现。
 */
#include "origin/common/debug/debug_logger.h"

#include <string_view>

#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// NOLINTNEXTLINE(misc-include-cleaner): SDK 窄头文件的平台宏由 windows.h 建立
#include <windows.h>

#include <minwindef.h>
#include <processthreadsapi.h>
#include <sysinfoapi.h>
#elif OS_LINUX
#include <sys/syscall.h>
#include <unistd.h>

#include <chrono>
#elif OS_MACOS
#include <pthread.h>

#include <chrono>
#else
#error "Unsupport system"
#endif

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <format>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>

#include "origin/common/base/singleton.h"
#include "origin/common/macros/compiler.h"

namespace {
int64_t get_now_timestamp_ms()
{
#if OS_WINDOWS
    FILETIME ft;
    // 获取当前系统时间，以FILETIME格式存储（从Windows纪元1601-01-01 00:00:00开始的100纳秒间隔数）
    GetSystemTimeAsFileTime(&ft);

    // 将FILETIME的高低位 DWORD 合并为64位无符号整数，得到完整的100纳秒单位时间戳
    constexpr int kFiletimeHighShiftBits = 32;  // FILETIME高32位左移位数
    const uint64_t file_time =
        (static_cast<uint64_t>(ft.dwHighDateTime) << kFiletimeHighShiftBits) | ft.dwLowDateTime;

    // 转换为Unix时间戳（毫秒级）：
    // 1. 先将100纳秒单位转换为毫秒（除以10000，因1毫秒=10000×100纳秒）
    // 2. 减去Windows纪元到Unix纪元（1970-01-01 00:00:00）的毫秒差值，得到标准Unix时间戳
    constexpr uint64_t kHundredNanosecondsPerMillisecond = 10000;
    constexpr uint64_t kWindowsEpochToUnixEpochMs = 11644473600000ULL;
    return static_cast<int64_t>((file_time / kHundredNanosecondsPerMillisecond)  // 转换为毫秒
                                - kWindowsEpochToUnixEpochMs                     // 校正到Unix纪元
    );
#else
    std::chrono::time_point const now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    return static_cast<int64_t>(ms.count());
#endif
}

std::string time_string()
{
    constexpr int64_t kMillisPerSecond = 1000;

    const auto timestamp = get_now_timestamp_ms();
    auto timer = static_cast<std::time_t>(timestamp / kMillisPerSecond);
    const auto millis = static_cast<int32_t>(timestamp % kMillisPerSecond);

    std::tm ltm{};
#if OS_WINDOWS
    // Windows 使用 localtime_s
    localtime_s(&ltm, &timer);
#else
    // Linux/macOS 使用 localtime_r
    localtime_r(&timer, &ltm);
#endif
    std::stringstream time_ss;

    time_ss << std::put_time(&ltm, "%Y-%m-%d %H:%M:%S");
    time_ss << "." << std::setfill('0') << std::setw(3) << millis;

    return time_ss.str();
}

size_t get_current_tid()
{
#if OS_WINDOWS
    return GetCurrentThreadId();
#elif OS_LINUX
    return static_cast<size_t>(syscall(SYS_gettid));
#elif OS_MACOS
    uint64_t tid;
    pthread_threadid_np(nullptr, &tid);
    return static_cast<size_t>(tid);
#else
    return 0;
#endif
}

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
const char* get_debug_log_lvl_str(OriginDbgLvl level)
{
    switch (level) {
        case ORG_DBG_LVL_TRACE:
            return "T";
        case ORG_DBG_LVL_DEBUG:
            return "D";
        case ORG_DBG_LVL_INFO:
            return "I";
        case ORG_DBG_LVL_WARN:
            return "W";
        case ORG_DBG_LVL_ERR:
            return "E";
        case ORG_DBG_LVL_FATAL:
            return "F";
        case ORG_DBG_LVL_OFF:
            return "O";
        default:
            return "UNKNOWN";
    }
}

class DebugLoggerImpl : public origin::common::base::SingletonBase<DebugLoggerImpl> {
    friend class SingletonBase;

public:
    OriginDbgLvl get_debug_log_level() { return log_level_; }

    void set_debug_log_level(const OriginDbgLvl level) { log_level_ = level; }

    [[nodiscard]] bool should_log(const OriginDbgLvl level) const
    {
        return (log_level_ != OriginDbgLvl::ORG_DBG_LVL_OFF && level >= log_level_);
    }

    void log_va(const char* file,
                const int line,
                const char* func,
                const OriginDbgLvl level,
                const char* format,
                va_list args)
    {
        log(file, line, func, level, va_list_to_string(format, args));
    }

    void log(const char* file,
             const int line,
             const char* func,
             const OriginDbgLvl level,
             const std::string& message)
    {
        const auto log_msg = format_log(level, message, file, line, func);
        std::lock_guard const lock(mtx_);
        if (level > ORG_DBG_LVL_INFO) {
            std::cerr << log_msg << std::endl;
        } else {
            std::cout << log_msg << std::endl;
        }
#if ORIGIN_BUILD_DEBUG || ORIGIN_BUILD_RELWITHDEBINFO || ORIGIN_DEBUG_LOG_ALL_LEVELS
        if (level == ORG_DBG_LVL_FATAL) {
            std::abort();
        }
#endif
    }

private:
    DebugLoggerImpl() = default;
    ~DebugLoggerImpl() override = default;

    static std::string format_log(const OriginDbgLvl level,
                                  const std::string& message,
                                  const char* file,
                                  int line,
                                  const char* func)
    {
        const std::string_view file_view = file ? std::string_view(file) : std::string_view{};
        const auto slash = file_view.find_last_of("/\\");
        const std::string_view base_name =
            slash == std::string_view::npos ? file_view : file_view.substr(slash + 1);

        return std::format("[{}][{}][Tid: {}][{}:{}][{}]: {}",
                           time_string(),
                           get_debug_log_lvl_str(level),
                           get_current_tid(),
                           base_name.empty() ? "<unknown>" : base_name,
                           line,
                           func ? func : "<unknown>",
                           message);
    }

private:
#if ORIGIN_BUILD_DEBUG || ORIGIN_BUILD_RELWITHDEBINFO
    OriginDbgLvl log_level_ = OriginDbgLvl::ORG_DBG_LVL_INFO;
#else
    OriginDbgLvl log_level_ = OriginDbgLvl::ORG_DBG_LVL_ERR;
#endif
    std::mutex mtx_;
};

}  // namespace

extern "C" {
OriginDbgLvl origin_get_debug_logger_level()
{
    return DebugLoggerImpl::instance().get_debug_log_level();
}

void origin_set_debug_logger_level(const OriginDbgLvl level)
{
    DebugLoggerImpl::instance().set_debug_log_level(level);
}

bool origin_debug_logger_should_log(const OriginDbgLvl level)
{
    return DebugLoggerImpl::instance().should_log(level);
}

void origin_debug_logger_c(const char* file,
                           const int line,
                           const char* func,
                           const OriginDbgLvl level,
                           const char* format,
                           ...)
{
    // C ABI 边界不允许异常穿出；格式化失败时退回固定文本。
    try {
        if (!DebugLoggerImpl::instance().should_log(level)) {
            return;
        }
        if (format == nullptr) {
            std::fputs("origin_debug_logger_c: format is nullptr\n", stderr);
            return;
        }

        va_list args;
        va_start(args, format);
        try {
            DebugLoggerImpl::instance().log_va(file, line, func, level, format, args);
        } catch (...) {
            std::fputs("origin_debug_logger_c: failed to format or write log\n", stderr);
        }
        va_end(args);
    } catch (...) {
        std::fputs("origin_debug_logger_c: failed inside logger\n", stderr);
    }
}
}

void origin_debug_logger_log(const char* file,
                             const int line,
                             const char* func,
                             const OriginDbgLvl level,
                             const std::string& message)
{
    if (origin_debug_logger_should_log(level)) {
        DebugLoggerImpl::instance().log(file, line, func, level, message);
    }
}
