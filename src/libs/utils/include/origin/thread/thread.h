/**
 * @file thread.h
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2025-08-07
 *
 * @copyright Copyright (c) 2025
 *
 */
#ifndef ORIGIN_THREAD_THREAD_H
#define ORIGIN_THREAD_THREAD_H

#include <string>

#include "origin/common/types/thread_types.h"

#include "origin/utils/utils_api.h"

namespace origin::thread {

/**
 * @brief 获取当前内核态线程ID
 *
 * @return 当前线程ID
 */
UTILS_API ThreadId get_curr_thread_id();

/**
 * @brief 设置线程名称
 *
 * 只写入当前线程的 thread-local 存储，不调用平台线程命名 API。
 *
 * @param name 线程名称；nullptr 按空串处理
 */
UTILS_API void set_curr_thread_name(const char* name);

/**
 * @brief 获取当前线程名称
 * @return 当前线程名称；未设置时为空串
 */
[[nodiscard]] UTILS_API std::string get_curr_thread_name();

}  // namespace origin::thread

#endif  // ORIGIN_THREAD_THREAD_H
