/**
 * @file task_pool_st.cpp
 * @brief task_pool_st 实现。
 */
#include <cstdint>
#include <memory>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/c/logging_c.h"
#include "origin/logging/detail/constants.h"

#include "c/detail/common_c.hpp"  // NOLINT(misc-include-cleaner): 这里定义了 C API 的桥接结构体
#include "task_pool.hpp"

using namespace origin::logging;

extern "C" {
TaskPoolSt* origin_create_task_pool(const uint32_t capacity, const uint32_t thread_cnt)
{
    try {
        return new TaskPoolSt(std::make_shared<TaskPool>(capacity, thread_cnt));
    } catch (...) {
        return nullptr;
    }
}

TaskPoolSt* origin_create_task_pool_default()
{
    return origin_create_task_pool(TASK_POOL_DEFAULT_CAPACITY, TASK_POOL_DEFAULT_THREAD_CNT);
}

void origin_destroy_task_pool(TaskPoolSt* task_pool)
{
    if (task_pool == nullptr) {
        return;
    }
    try {
        if (task_pool->ptr != nullptr) {
            ORIGIN_DEBUG_DBG("Release TaskPoolSt. UseCnt: {}. {}.",
                             task_pool->ptr.use_count(),
                             task_pool->ptr->param_string());
            task_pool->ptr.reset();
        }
    } catch (...) {
        // C ABI 边界不允许异常穿出；析构仍需继续。
    }
    delete task_pool;
}
}
