/**
 * @file debug_logger.cpp
 * @brief debug_logger C++ 实现。
 */
#include "origin/common/debug/debug_logger.hpp"

#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
// NOLINTNEXTLINE(misc-include-cleaner): SDK 窄头文件的平台宏由 windows.h 建立
#include <windows.h>

#if COMPILER_MSVC
#include <corecrt_share.h>
#else  // !COMPILER_MSVC
#include <share.h>
#endif  // COMPILER_MSVC
#include <corecrt_wstdio.h>
#include <minwindef.h>
#include <processthreadsapi.h>
#include <stringapiset.h>
#include <sysinfoapi.h>
#include <winnls.h>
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
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <format>
#include <iomanip>
#include <limits>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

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

#if OS_WINDOWS
bool utf8_to_wide(const std::string& utf8, std::wstring& out)
{
    if (utf8.empty() || utf8.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
        return false;
    }

    const int length = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (length <= 0) {
        return false;
    }

    std::wstring wide(static_cast<size_t>(length), L'\0');
    if (MultiByteToWideChar(CP_UTF8,
                            MB_ERR_INVALID_CHARS,
                            utf8.data(),
                            static_cast<int>(utf8.size()),
                            wide.data(),
                            length) != length) {
        return false;
    }
    out = std::move(wide);
    return true;
}
#else
// 严格校验 UTF-8：拒绝截断序列、非法续字节、overlong、UTF-16 代理区及超出 U+10FFFF 的码点。
bool is_valid_utf8(std::string_view utf8) noexcept
{
    size_t i = 0;
    while (i < utf8.size()) {
        const auto lead = static_cast<unsigned char>(utf8[i]);
        if (lead < 0x80U) {
            ++i;
            continue;
        }

        size_t length = 0;
        char32_t value = 0;
        char32_t min_value = 0;
        if ((lead & 0xE0U) == 0xC0U) {
            length = 2;
            value = lead & 0x1FU;
            min_value = 0x80U;
        } else if ((lead & 0xF0U) == 0xE0U) {
            length = 3;
            value = lead & 0x0FU;
            min_value = 0x800U;
        } else if ((lead & 0xF8U) == 0xF0U) {
            length = 4;
            value = lead & 0x07U;
            min_value = 0x10000U;
        } else {
            return false;
        }

        if (i + length > utf8.size()) {
            return false;
        }
        for (size_t k = 1; k < length; ++k) {
            const auto continuation = static_cast<unsigned char>(utf8[i + k]);
            if ((continuation & 0xC0U) != 0x80U) {
                return false;
            }
            value = (value << 6) | (continuation & 0x3FU);
        }
        if (value < min_value || (value >= 0xD800U && value <= 0xDFFFU) || value > 0x10FFFFU) {
            return false;
        }
        i += length;
    }
    return true;
}
#endif

std::FILE* open_log_file(const std::string& utf8_path, const bool overwrite)
{
    if (utf8_path.empty()) {
        return nullptr;
    }
#if OS_WINDOWS
    std::wstring wide;
    if (!utf8_to_wide(utf8_path, wide)) {
        return nullptr;
    }
    // 使用 _wfsopen + _SH_DENYNO 保持共享读语义，并避免 MSVC 的 _wfopen 弃用告警。
    return _wfsopen(wide.c_str(), overwrite ? L"w" : L"a", _SH_DENYNO);
#else
    if (!is_valid_utf8(utf8_path)) {
        return nullptr;
    }
    return std::fopen(utf8_path.c_str(), overwrite ? "w" : "a");
#endif
}
}  // namespace

namespace origin::debug {

class DebugLogger::Impl {
public:
    ~Impl()
    {
        // 只关闭自己打开的文件句柄，不关闭标准流。
        if (stream_ != stdout && stream_ != stderr) {
            std::fclose(stream_);
        }
    }

    [[nodiscard]] Level get_level() const { return log_level_; }

    void set_level(const Level level) { log_level_ = level; }

    [[nodiscard]] bool should_log(const Level level) const
    {
        return (log_level_ != Level::Off && level >= log_level_);
    }

    bool set_output(const Output output, const std::string& utf8_path, const bool overwrite)
    {
        if (static_cast<int>(output) < 0 || static_cast<int>(output) > 2) {
            return false;
        }

        std::lock_guard const lock(mtx_);
        std::FILE* new_stream = nullptr;
        if (output == Output::File) {
            new_stream = open_log_file(utf8_path, overwrite);
            if (new_stream == nullptr) {
                return false;
            }
        } else {
            new_stream = (output == Output::Stderr) ? stderr : stdout;
        }

        // 只有新目标就绪后才替换，失败时保持原输出不变。
        if (stream_ != stdout && stream_ != stderr) {
            std::fclose(stream_);
        }
        stream_ = new_stream;
        return true;
    }

    void log(const char* file,
             const int line,
             const char* func,
             const Level level,
             const std::string& message)
    {
        const auto log_msg = format_log(level, message, file, line, func);
        std::lock_guard const lock(mtx_);
        // stdout / stderr / 文件都是 FILE*，统一走 fwrite + fflush。
        std::fwrite(log_msg.data(), 1, log_msg.size(), stream_);
        std::fputc('\n', stream_);
        // 每条写入后立即 flush，保证 FATAL abort 或崩溃时不丢最后一条日志。
        std::fflush(stream_);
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
    std::FILE* stream_ = stdout;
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

bool DebugLogger::set_output(const Output output, const std::string& utf8_path, const bool overwrite)
{
    return p_impl_->set_output(output, utf8_path, overwrite);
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
