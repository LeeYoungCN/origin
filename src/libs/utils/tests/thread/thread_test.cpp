/**
 * @file thread_test.cpp
 * @brief 线程工具测试。
 */

#include "origin/thread/thread.h"

#include "gtest/gtest.h"

#include <string>
using namespace origin::thread;
TEST(ThreadUtilsTest, ThreadId)
{
    EXPECT_NE(get_curr_thread_id(), 0);
}

TEST(ThreadUtilsTest, ThreadName)
{
    EXPECT_EQ(get_curr_thread_name(), "");
    set_curr_thread_name("main");
    EXPECT_EQ(get_curr_thread_name(), "main");
    set_curr_thread_name(nullptr);
    EXPECT_EQ(get_curr_thread_name(), "");
}
