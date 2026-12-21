/**
 * @file test_concurrent_blocking_queue_st.cpp
 * @brief test_concurrent_blocking_queue_st 测试。
 */
#include "gtest/gtest.h"

#include <cstdint>
#include <stdexcept>
#include <string>

#include "origin/container/concurrent_blocking_queue.hpp"

namespace test::test_container::test_concurrent_queue {
using namespace origin::container;

class TestConcurrentBlockingQueueSt : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override {};
};

TEST_F(TestConcurrentBlockingQueueSt, create_default)
{
    auto q = ConcurrentBlockingQueue<uint32_t>();
    EXPECT_EQ(q.size(), 0);
    EXPECT_EQ(q.capacity(), kConcurrentBlockingQueueDefaultCapacity);
    EXPECT_TRUE(q.empty());
}

TEST_F(TestConcurrentBlockingQueueSt, create_capacity)
{
    auto q = ConcurrentBlockingQueue<uint32_t>(1024);
    EXPECT_EQ(q.size(), 0);
    EXPECT_EQ(q.capacity(), 1024);
    EXPECT_TRUE(q.empty());
}

TEST_F(TestConcurrentBlockingQueueSt, create_capacity_invalid)
{
    EXPECT_THROW(ConcurrentBlockingQueue<uint32_t>(0), std::invalid_argument);
}

TEST_F(TestConcurrentBlockingQueueSt, out_of_range)
{
    uint32_t capacity = 4;
    auto queue = ConcurrentBlockingQueue<uint32_t>(capacity);
    EXPECT_EQ(capacity, queue.capacity());
    EXPECT_TRUE(queue.empty());

    for (uint32_t i = 0; i < capacity; i++) {
        EXPECT_TRUE(queue.enqueue(i)) << "i = " << i;
        EXPECT_EQ(i + 1, queue.size());
        EXPECT_THROW(static_cast<void>(queue.at(i + 1)), std::out_of_range);
        EXPECT_EQ(i + 1, queue.size());
    }
}

TEST_F(TestConcurrentBlockingQueueSt, exception_releases_lock)
{
    auto queue = ConcurrentBlockingQueue<uint32_t>(2);

    EXPECT_THROW(static_cast<void>(queue.at(0)), std::out_of_range);
    EXPECT_TRUE(queue.enqueue(1));
    EXPECT_EQ(queue.size(), 1);
}

TEST_F(TestConcurrentBlockingQueueSt, enqueue)
{
    uint32_t capacity = 100;
    auto queue = ConcurrentBlockingQueue<uint32_t>(capacity);

    EXPECT_EQ(capacity, queue.capacity());
    EXPECT_TRUE(queue.empty());

    for (uint32_t i = 0; i < capacity; i++) {
        EXPECT_TRUE(queue.enqueue(i)) << "i = " << i;
        EXPECT_EQ(i + 1, queue.size());
        EXPECT_EQ(queue[i], i);
    }

    EXPECT_FALSE(queue.enqueue(0));
    EXPECT_TRUE(queue.full());
}

TEST_F(TestConcurrentBlockingQueueSt, at_returns_snapshot)
{
    ConcurrentBlockingQueue<std::string> queue(4);
    ASSERT_TRUE(queue.enqueue("first"));

    const std::string snapshot = queue.at(0);
    const std::string subscript = queue[0];

    std::string dequeued;
    ASSERT_TRUE(queue.dequeue(dequeued));

    EXPECT_EQ(snapshot, "first");
    EXPECT_EQ(subscript, "first");
    EXPECT_EQ(dequeued, "first");
    EXPECT_THROW(static_cast<void>(queue.at(0)), std::out_of_range);
}

TEST_F(TestConcurrentBlockingQueueSt, enqueue_overrun)
{
    uint32_t capacity = 100;
    auto queue = ConcurrentBlockingQueue<uint32_t>(capacity);

    EXPECT_EQ(capacity, queue.capacity());
    EXPECT_TRUE(queue.empty());

    for (uint32_t i = 0; i < 2 * capacity; i++) {
        queue.enqueue_overrun(i);
        if (i < capacity) {
            EXPECT_EQ(i + 1, queue.size());
        } else {
            EXPECT_EQ(capacity, queue.size());
            EXPECT_EQ(queue[0], i - capacity + 1);
        }
    }

    for (uint32_t i = 0; i < capacity; ++i) {
        EXPECT_EQ(queue.at(i), capacity + i);
    }
}

TEST_F(TestConcurrentBlockingQueueSt, enqueue_discard_counter)
{
    uint32_t capacity = 100;
    auto queue = ConcurrentBlockingQueue<uint32_t>(capacity);

    EXPECT_EQ(capacity, queue.capacity());
    EXPECT_TRUE(queue.empty());

    for (uint32_t i = 0; i < 2 * capacity; i++) {
        auto result = queue.enqueue(i);
        if (i < capacity) {
            EXPECT_TRUE(result);
            EXPECT_EQ(i + 1, queue.size());
        } else {
            EXPECT_EQ(capacity, queue.size());
            EXPECT_FALSE(result);
            EXPECT_EQ(i - capacity + 1, queue.discard_counter());
        }
    }
}

TEST_F(TestConcurrentBlockingQueueSt, dequeue)
{
    uint32_t capacity = 100;
    auto queue = ConcurrentBlockingQueue<uint32_t>(capacity);

    for (uint32_t i = 0; i < capacity; i++) {
        queue.enqueue(i);
    }

    for (uint32_t i = 0; i < 2 * capacity; i++) {
        uint32_t n = 0;
        if (i < capacity) {
            EXPECT_TRUE(queue.dequeue(n));
            EXPECT_EQ(n, i);
            EXPECT_EQ(capacity - i - 1, queue.size());
        } else {
            EXPECT_FALSE(queue.dequeue(n));
            EXPECT_EQ(n, 0);
            EXPECT_TRUE(queue.empty());
            EXPECT_EQ(queue.size(), 0);
        }
    }
}

TEST_F(TestConcurrentBlockingQueueSt, queue_and_dequeue_wait_for)
{
    uint32_t capacity = kConcurrentBlockingQueueDefaultCapacity;
    auto queue = ConcurrentBlockingQueue<uint32_t>(capacity);

    for (uint32_t i = 0; i < capacity; i++) {
        EXPECT_TRUE(queue.enqueue_wait_for(i));
    }

    uint32_t last_num = 0;
    for (uint32_t i = 0; i < capacity / 2; i++) {
        EXPECT_TRUE(queue.dequeue_wait_for(last_num));
    }

    for (uint32_t i = 0; i < capacity / 2; i++) {
        EXPECT_TRUE(queue.enqueue_wait_for(capacity + i));
    }

    for (uint32_t i = 0; i < capacity; i++) {
        EXPECT_EQ(queue[i], capacity / 2 + i);
    }
}
// 验证 dequeue_try 在队列为空时返回 false，有元素时成功出队。
TEST_F(TestConcurrentBlockingQueueSt, dequeue_try)
{
    auto queue = ConcurrentBlockingQueue<uint32_t>(2);
    uint32_t item = 0;

    EXPECT_FALSE(queue.dequeue_try(item));

    EXPECT_TRUE(queue.enqueue(7));
    EXPECT_TRUE(queue.dequeue_try(item));
    EXPECT_EQ(item, 7);
    EXPECT_TRUE(queue.empty());
}

}  // namespace test::test_container::test_concurrent_queue
