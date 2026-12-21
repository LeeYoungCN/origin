/**
 * @file thread_utils.cpp
 * @brief 线程信息查询实现。
 */

#include "origin/thread/thread.h"

#if OS_WINDOWS

// SDK 窄头文件依赖 windows.h 先建立目标架构与基础类型；include-cleaner
// 无法识别这种依赖，因此保留 windows.h 并显式标记为需要。
// NOLINTNEXTLINE(misc-include-cleaner)
#include <windows.h>  // IWYU pragma: keep

#include <processthreadsapi.h>

#elif OS_LINUX
#include <sys/syscall.h>
#include <unistd.h>
#elif OS_MACOS
#include <pthread.h>

#include <cstdint>
#else
#error "Unsupport system"
#endif

#include <string>

#include "origin/common/macros/compiler.h"
#include "origin/common/types/thread_types.h"

namespace {

thread_local std::string g_thread_name;

ThreadId get_current_thread_id_internal()
{
#if OS_WINDOWS
    return static_cast<ThreadId>(GetCurrentThreadId());
#elif OS_LINUX
    return static_cast<ThreadId>(syscall(SYS_gettid));
#elif OS_MACOS
    uint64_t tid;
    pthread_threadid_np(nullptr, &tid);
    return static_cast<ThreadId>(tid);
#else
    return 0;
#endif
}
}  // namespace

namespace origin::thread {

ThreadId get_curr_thread_id()
{
    thread_local ThreadId const tid = get_current_thread_id_internal();
    return tid;
}

void set_curr_thread_name(const char* name)
{
    g_thread_name = name == nullptr ? "" : name;
}

std::string get_curr_thread_name()
{
    return g_thread_name;
}

}  // namespace origin::thread
