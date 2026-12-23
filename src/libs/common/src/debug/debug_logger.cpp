/**
 * @file debug_logger.cpp
 * @brief debug_logger C++ 实现。
 */
#include "origin/common/debug/debug_logger.hpp"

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
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <format>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>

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

const char* get_debug_log_lvl_str(origin::debug::Level level)
{
    switch (level) {
        case origin::debug::Level::Trace:
            return "T";
        case origin::debug::Level::Debug:
            return "D";
        case origin::debug::Level::Info:
            return "I";
        case origin::debug::Level::Warn:
            return "W";
        case origin::debug::Level::Error:
            return "E";
        case origin::debug::Level::Fatal:
            return "F";
        case origin::debug::Level::Off:
            return "O";
        default:
            return "UNKNOWN";
    }
}
}  // namespace

namespace origin::debug {

class DebugLogger::Impl {
public:
    [[nodiscard]] Level get_level() const { return log_level_; }

    void set_level(const Level level) { log_level_ = level; }

    [[nodiscard]] bool should_log(const Level level) const
    {
        return (log_level_ != Level::Off && level >= log_level_);
    }

    void log(const char* file,
             const int line,
             const char* func,
             const Level level,
             const std::string& message)
    {
        const auto log_msg = format_log(level, message, file, line, func);
        std::lock_guard const lock(mtx_);
        if (level > Level::Info) {
            std::cerr << log_msg << std::endl;
        } else {
            std::cout << log_msg << std::endl;
        }
#if ORIGIN_BUILD_DEBUG || ORIGIN_BUILD_RELWITHDEBINFO || ORIGIN_DEBUG_LOG_ALL_LEVELS
        if (level == Level::Fatal) {
            std::abort();
        }
#endif
    }

private:
    static std::string format_log(
        const Level level, const std::string& message, const char* file, int line, const char* func)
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
    Level log_level_ = Level::Info;
#else
    Level log_level_ = Level::Error;
#endif
    std::mutex mtx_;
};

DebugLogger& DebugLogger::instance()
{
    static DebugLogger s_instance;
    return s_instance;
}

DebugLogger::DebugLogger() : p_impl_(std::make_unique<Impl>()) {}

DebugLogger::~DebugLogger() = default;

Level DebugLogger::get_level() const
{
    return p_impl_->get_level();
}

void DebugLogger::set_level(const Level level)
{
    p_impl_->set_level(level);
}

bool DebugLogger::should_log(const Level level) const
{
    return p_impl_->should_log(level);
}

void DebugLogger::log(const char* file,
                      const int line,
                      const char* func,
                      const Level level,
                      const std::string& message)
{
    if (p_impl_->should_log(level)) {
        p_impl_->log(file, line, func, level, message);
    }
}
}  // namespace origin::debug
