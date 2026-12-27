/**
 * @file debug_logger_test.cpp
 * @brief 调试日志输出目标测试。
 */
#include "origin/common/debug/debug_logger.hpp"

#include "gtest/gtest.h"

#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "origin/common/debug/debug_logger_c.h"
#include "origin/common/macros/compiler.h"

#if OS_WINDOWS
#if COMPILER_MSVC
#include <corecrt_share.h>
#else  // !COMPILER_MSVC
#include <share.h>
#endif  // COMPILER_MSVC
#include <corecrt_wstdio.h>
// UCRT 的 _dup/_dup2/_close 由 io.h 声明，clang-tidy 在 MinGW 编译数据库下无法识别其符号归属。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace common_test {
namespace {

using origin::debug::Level;
using origin::debug::Output;

// 每个用例结束都恢复默认输出，避免影响同进程其他测试。
class DebugOutputGuard {
public:
    DebugOutputGuard() = default;
    ~DebugOutputGuard()
    {
        (void)origin::debug::DebugLogger::instance().set_output(Output::Stdout);
    }
    DebugOutputGuard(const DebugOutputGuard&) = delete;
    DebugOutputGuard& operator=(const DebugOutputGuard&) = delete;
};

class TempFileGuard {
public:
    explicit TempFileGuard(std::filesystem::path path) : path_(std::move(path)) {}
    ~TempFileGuard()
    {
        std::error_code ec;
        std::filesystem::remove(path_, ec);
    }
    TempFileGuard(const TempFileGuard&) = delete;
    TempFileGuard& operator=(const TempFileGuard&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return path_; }
    [[nodiscard]] std::string utf8_path() const
    {
        const std::u8string u8 = path_.u8string();
        return {reinterpret_cast<const char*>(u8.data()), u8.size()};
    }

private:
    std::filesystem::path path_;
};

TempFileGuard make_temp_file(const std::u8string& name)
{
    std::filesystem::path path = std::filesystem::temp_directory_path();
    path /= name;
    return TempFileGuard(path);
}

std::string read_all(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

size_t count_lines(const std::string& text)
{
    size_t lines = 0;
    for (const char ch : text) {
        if (ch == '\n') {
            ++lines;
        }
    }
    return lines;
}

void log_error(const std::string& message)
{
    origin::debug::DebugLogger::instance().log(
        __FILE__, __LINE__, __func__, Level::Error, message);
}

void log_at(Level level, const std::string& message)
{
    origin::debug::DebugLogger::instance().log(__FILE__, __LINE__, __func__, level, message);
}

// NOLINTBEGIN(misc-include-cleaner): clang-tidy 在 MinGW 编译数据库下无法把 UCRT 的
// _fileno/_dup/_dup2/_close 关联到已直接包含的 stdio.h / io.h。
std::FILE* open_capture_file(const std::filesystem::path& path)
{
#if OS_WINDOWS
    return _wfsopen(path.c_str(), L"wb", _SH_DENYNO);
#else
    return std::fopen(path.c_str(), "wb");
#endif
}

int file_descriptor(std::FILE* stream)
{
#if OS_WINDOWS
    return _fileno(stream);
#else
    return fileno(stream);
#endif
}

int duplicate_fd(const int fd)
{
#if OS_WINDOWS
    return _dup(fd);
#else
    return dup(fd);
#endif
}

void redirect_fd(const int from_fd, const int to_fd)
{
#if OS_WINDOWS
    _dup2(from_fd, to_fd);
#else
    dup2(from_fd, to_fd);
#endif
}

void close_fd(const int fd)
{
#if OS_WINDOWS
    _close(fd);
#else
    close(fd);
#endif
}
// NOLINTEND(misc-include-cleaner)

// 实现统一用 FILE*（stdout / stderr / 文件）写入，测试按文件描述符重定向来捕获。
class StdFileRedirectGuard {
public:
    StdFileRedirectGuard(std::FILE* capture_file, std::FILE* target_stream)
        : target_fd_(file_descriptor(target_stream)), saved_fd_(duplicate_fd(target_fd_))
    {
        std::fflush(target_stream);
        redirect_fd(file_descriptor(capture_file), target_fd_);
    }
    ~StdFileRedirectGuard()
    {
        std::fflush(stdout);
        std::fflush(stderr);
        redirect_fd(saved_fd_, target_fd_);
        close_fd(saved_fd_);
    }
    StdFileRedirectGuard(const StdFileRedirectGuard&) = delete;
    StdFileRedirectGuard& operator=(const StdFileRedirectGuard&) = delete;

private:
    int target_fd_;
    int saved_fd_;
};

TEST(DebugLoggerTest, SetFileAppendAndOverwrite)
{
    DebugOutputGuard output_guard;
    auto temp = make_temp_file(u8"origin_debug_logger_append.log");
    std::filesystem::remove(temp.path());

    ASSERT_TRUE(origin::debug::DebugLogger::instance().set_output(
        Output::File, temp.utf8_path(), false));
    log_error("append first");
    log_error("append second");
    ASSERT_TRUE(origin::debug::DebugLogger::instance().set_output(Output::Stdout));

    std::string content = read_all(temp.path());
    EXPECT_EQ(count_lines(content), 2u);
    EXPECT_NE(content.find("append first"), std::string::npos);
    EXPECT_NE(content.find("append second"), std::string::npos);

    ASSERT_TRUE(origin::debug::DebugLogger::instance().set_output(
        Output::File, temp.utf8_path(), false));
    log_error("append third");
    ASSERT_TRUE(origin::debug::DebugLogger::instance().set_output(Output::Stdout));

    content = read_all(temp.path());
    EXPECT_EQ(count_lines(content), 3u);
    EXPECT_NE(content.find("append third"), std::string::npos);

    ASSERT_TRUE(origin::debug::DebugLogger::instance().set_output(
        Output::File, temp.utf8_path(), true));
    log_error("overwrite only");
    ASSERT_TRUE(origin::debug::DebugLogger::instance().set_output(Output::Stdout));

    content = read_all(temp.path());
    EXPECT_EQ(count_lines(content), 1u);
    EXPECT_NE(content.find("overwrite only"), std::string::npos);
    EXPECT_EQ(content.find("append first"), std::string::npos);
}

TEST(DebugLoggerTest, Utf8FilePath)
{
    DebugOutputGuard output_guard;
    auto temp = make_temp_file(u8"origin_debug_日志测试.log");
    std::filesystem::remove(temp.path());

    ASSERT_TRUE(origin::debug::DebugLogger::instance().set_output(
        Output::File, temp.utf8_path(), true));
    log_error("utf8 path works");
    ASSERT_TRUE(origin::debug::DebugLogger::instance().set_output(Output::Stdout));

    const std::string content = read_all(temp.path());
    EXPECT_NE(content.find("utf8 path works"), std::string::npos);
}

TEST(DebugLoggerTest, InvalidInputsKeepPreviousOutput)
{
    DebugOutputGuard output_guard;
    auto temp = make_temp_file(u8"origin_debug_logger_invalid.log");
    std::filesystem::remove(temp.path());

    auto& logger = origin::debug::DebugLogger::instance();
    ASSERT_TRUE(logger.set_output(Output::File, temp.utf8_path(), false));

    EXPECT_FALSE(logger.set_output(Output::File, "", false));
    EXPECT_FALSE(logger.set_output(Output::File, std::string("\xFF\xFE"), false));
    const auto missing_dir = std::filesystem::temp_directory_path() /
                             u8"origin_debug_logger_no_such_dir" / u8"log.txt";
    const std::u8string missing_u8 = missing_dir.u8string();
    EXPECT_FALSE(logger.set_output(
        Output::File,
        std::string(reinterpret_cast<const char*>(missing_u8.data()), missing_u8.size()),
        false));
    EXPECT_FALSE(logger.set_output(static_cast<Output>(99)));

    log_error("still in file");
    ASSERT_TRUE(logger.set_output(Output::Stdout));

    const std::string content = read_all(temp.path());
    EXPECT_EQ(count_lines(content), 1u);
    EXPECT_NE(content.find("still in file"), std::string::npos);
}

TEST(DebugLoggerTest, SingleOutputStream)
{
    DebugOutputGuard output_guard;
    auto out_capture = make_temp_file(u8"origin_debug_logger_stdout.log");
    auto err_capture = make_temp_file(u8"origin_debug_logger_stderr.log");
    auto& logger = origin::debug::DebugLogger::instance();

    ASSERT_TRUE(logger.set_output(Output::Stdout));
    std::FILE* out_file = open_capture_file(out_capture.path());
    std::FILE* err_file = open_capture_file(err_capture.path());
    ASSERT_NE(out_file, nullptr);
    ASSERT_NE(err_file, nullptr);
    {
        StdFileRedirectGuard out_guard(out_file, stdout);
        StdFileRedirectGuard err_guard(err_file, stderr);
        log_at(Level::Info, "stdout info line");
        log_at(Level::Warn, "stdout warn line");
        log_at(Level::Error, "stdout error line");
    }
    std::fclose(out_file);
    std::fclose(err_file);

    const std::string out_content = read_all(out_capture.path());
    EXPECT_NE(out_content.find("stdout info line"), std::string::npos);
    EXPECT_NE(out_content.find("stdout warn line"), std::string::npos);
    EXPECT_NE(out_content.find("stdout error line"), std::string::npos);
    EXPECT_EQ(read_all(err_capture.path()).find("stdout "), std::string::npos);

    ASSERT_TRUE(logger.set_output(Output::Stderr));
    out_file = open_capture_file(out_capture.path());
    err_file = open_capture_file(err_capture.path());
    ASSERT_NE(out_file, nullptr);
    ASSERT_NE(err_file, nullptr);
    {
        StdFileRedirectGuard out_guard(out_file, stdout);
        StdFileRedirectGuard err_guard(err_file, stderr);
        log_at(Level::Info, "stderr info line");
        log_at(Level::Error, "stderr error line");
    }
    std::fclose(out_file);
    std::fclose(err_file);

    const std::string stderr_content = read_all(err_capture.path());
    EXPECT_NE(stderr_content.find("stderr info line"), std::string::npos);
    EXPECT_NE(stderr_content.find("stderr error line"), std::string::npos);
    EXPECT_EQ(read_all(out_capture.path()).find("stderr "), std::string::npos);
}

TEST(DebugLoggerTest, CApiMatchesCpp)
{
    DebugOutputGuard output_guard;
    auto temp = make_temp_file(u8"origin_debug_logger_c_api.log");
    std::filesystem::remove(temp.path());

    ASSERT_TRUE(origin_debug_logger_set_output(
        ORIGIN_DEBUG_OUTPUT_FILE, temp.utf8_path().c_str(), true));
    ORIGIN_DEBUG_C_ERROR("c api message %d", 42);
    ASSERT_TRUE(origin_debug_logger_set_output(ORIGIN_DEBUG_OUTPUT_STDOUT, nullptr, false));

    const std::string content = read_all(temp.path());
    EXPECT_EQ(count_lines(content), 1u);
    EXPECT_NE(content.find("c api message 42"), std::string::npos);

    EXPECT_FALSE(origin_debug_logger_set_output(ORIGIN_DEBUG_OUTPUT_FILE, nullptr, false));
    EXPECT_TRUE(origin_debug_logger_set_output(ORIGIN_DEBUG_OUTPUT_STDOUT, nullptr, false));
}

TEST(DebugLoggerTest, ConcurrentFileWrites)
{
    DebugOutputGuard output_guard;
    auto temp = make_temp_file(u8"origin_debug_logger_concurrent.log");
    std::filesystem::remove(temp.path());

    auto& logger = origin::debug::DebugLogger::instance();
    ASSERT_TRUE(logger.set_output(Output::File, temp.utf8_path(), true));

    constexpr int kThreads = 4;
    constexpr int kPerThread = 20;
    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([t]() {
            for (int i = 0; i < kPerThread; ++i) {
                log_error("concurrent " + std::to_string(t) + " " + std::to_string(i));
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    ASSERT_TRUE(logger.set_output(Output::Stdout));

    const std::string content = read_all(temp.path());
    EXPECT_EQ(count_lines(content), static_cast<size_t>(kThreads * kPerThread));
    for (int t = 0; t < kThreads; ++t) {
        for (int i = 0; i < kPerThread; ++i) {
            EXPECT_NE(content.find("concurrent " + std::to_string(t) + " " + std::to_string(i)),
                      std::string::npos);
        }
    }
}

}  // namespace
}  // namespace common_test
