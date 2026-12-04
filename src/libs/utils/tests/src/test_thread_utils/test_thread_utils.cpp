/**
 * @file test_thread_utils.cpp
 * @brief 线程工具测试。
 */

#include "gtest/gtest.h"

#include <string>

#include "origin/thread/thread.h"
using namespace origin::thread;
TEST(TestThreadUtils, ThreadId)
{
    EXPECT_NE(get_curr_thread_id(), 0);
}

TEST(TestThreadUtils, ThreadName)
{
    EXPECT_EQ(get_curr_thread_name(), "");
    set_curr_thread_name("main");
    EXPECT_EQ(get_curr_thread_name(), "main");
    set_curr_thread_name(nullptr);
    EXPECT_EQ(get_curr_thread_name(), "");
}
