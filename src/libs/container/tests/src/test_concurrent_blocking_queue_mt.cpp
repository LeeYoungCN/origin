/**
 * @file test_concurrent_blocking_queue_mt.cpp
 * @brief test_concurrent_blocking_queue_mt 测试。
 */
#include "gtest/gtest.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/thread_types.h"

#include "origin/container/concurrent_blocking_queue.hpp"

#include "origin/date_time/date_time.h"
#include "origin/thread/thread.h"

namespace {
constexpr uint32_t kMaxNum = 2048;
}

namespace test::test_container::test_concurrent_queue {
using namespace origin::container;
using namespace origin::date_time;
using namespace origin::thread;

struct TestEntry {
    uint32_t num;
    ThreadId tid;

    TestEntry() : num(0), tid(get_curr_thread_id()) {}
    explicit TestEntry(uint32_t n) : num(n), tid(get_curr_thread_id()) {}
};

class TestConcurrentBlockingQueueMt : public ::testing::Test {
protected:
    static void SetUpTestSuite() {}
    static void TearDownTestSuite() {}
    void SetUp() override {};
    void TearDown() override;

protected:
    std::shared_ptr<ConcurrentBlockingQueue<TestEntry>> queue_;
    std::vector<std::thread> threads_;
    uint32_t producer_cnt_ = 0;
    std::atomic<bool> is_running_ = true;

    uint32_t total_produce_item_cnt_ = 0;
    std::atomic<uint32_t> total_consume_item_cnt_ = 0;
    std::map<ThreadId, std::vector<TestEntry>> item_map_;
    std::mutex map_mtx_;

protected:
    void producer_loop();
    void consumer_loop_wait();
    void consumer_loop_wait_for();
    void start_thread(uint32_t producer_cnt, uint32_t consumer_cnt);
    void wait_finish();
    void test_result();
    void run_test(uint32_t producer_cnt,
                  uint32_t consumer_cnt,
                  uint32_t capacity = kConcurrentBlockingQueueDefaultCapacity);
};

void TestConcurrentBlockingQueueMt::TearDown()
{
    for (auto& t : threads_) {
        t.join();
    }
}

void TestConcurrentBlockingQueueMt::producer_loop()
{
    ORIGIN_DEBUG_TRACE("Producer thread start. curr: {}, max: {}.",
                       total_consume_item_cnt_.load(),
                       total_produce_item_cnt_);
    for (uint32_t i = 0; i < kMaxNum; ++i) {
        queue_->enqueue_wait(TestEntry(i));
    }
    ORIGIN_DEBUG_TRACE("Producer thread finish. curr: {}, max: {}.",
                       total_consume_item_cnt_.load(),
                       total_produce_item_cnt_);
}

void TestConcurrentBlockingQueueMt::consumer_loop_wait()
{
    ORIGIN_DEBUG_TRACE("Consumer thread start. Curr total consume: {}, max: {}.",
                       total_consume_item_cnt_.load(),
                       total_produce_item_cnt_);
    [[maybe_unused]] uint32_t dequeue_item_cnt = 0;
    while (total_consume_item_cnt_ < total_produce_item_cnt_) {
        std::lock_guard lock(map_mtx_);
        TestEntry entry;
        queue_->dequeue_wait(entry);
        item_map_[entry.tid].emplace_back(entry);
        ++total_consume_item_cnt_;
        ++dequeue_item_cnt;
    }
    ORIGIN_DEBUG_TRACE("Consumer thread finish. thread consume: {}, max: {}.",
                       dequeue_item_cnt,
                       total_produce_item_cnt_);
}

void TestConcurrentBlockingQueueMt::consumer_loop_wait_for()
{
    ORIGIN_DEBUG_TRACE("Consumer thread start. curr total consume: {}, max: {}.",
                       total_consume_item_cnt_.load(),
                       total_produce_item_cnt_);
    [[maybe_unused]] uint32_t thread_consume_item_cnt = 0;
    while (is_running_) {
        std::lock_guard lock(map_mtx_);
        TestEntry entry;
        if (queue_->dequeue_wait_for(entry)) {
            item_map_[entry.tid].emplace_back(entry);
            ++total_consume_item_cnt_;
            ++thread_consume_item_cnt;
        }
    }
    ORIGIN_DEBUG_TRACE("Consumer thread finish. thread consume: {}, max: {}.",
                       thread_consume_item_cnt,
                       total_produce_item_cnt_);
}

void TestConcurrentBlockingQueueMt::start_thread(uint32_t producer_cnt, uint32_t consumer_cnt)
{
    for (uint32_t i = 0; i < producer_cnt; i++) {
        threads_.emplace_back(&TestConcurrentBlockingQueueMt::producer_loop, this);
    }

    if (producer_cnt > 1) {
        for (uint32_t i = 0; i < consumer_cnt; i++) {
            threads_.emplace_back(&TestConcurrentBlockingQueueMt::consumer_loop_wait_for, this);
        }
    } else {
        threads_.emplace_back(&TestConcurrentBlockingQueueMt::consumer_loop_wait, this);
    }
}

void TestConcurrentBlockingQueueMt::wait_finish()
{
    while (total_consume_item_cnt_ < total_produce_item_cnt_) {
        sleep_ms(1);
    }
    is_running_ = false;
}

void TestConcurrentBlockingQueueMt::test_result()
{
    EXPECT_EQ(item_map_.size(), producer_cnt_);
    for (auto& [tid, entries] : item_map_) {
        EXPECT_EQ(entries.size(), kMaxNum);
        for (uint32_t i = 0; i < entries.size(); i++) {
            EXPECT_EQ(entries[i].tid, tid);
            EXPECT_EQ(entries[i].num, i);
        }
    }
}

void TestConcurrentBlockingQueueMt::run_test(uint32_t producer_cnt,
                                             uint32_t consumer_cnt,
                                             uint32_t capacity)
{
    producer_cnt_ = producer_cnt;
    total_produce_item_cnt_ = producer_cnt * kMaxNum;
    total_consume_item_cnt_ = 0;
    queue_ = std::make_shared<ConcurrentBlockingQueue<TestEntry>>(capacity);
    start_thread(producer_cnt, consumer_cnt);
    wait_finish();
    test_result();
}

TEST_F(TestConcurrentBlockingQueueMt, spsc)
{
    run_test(1, 1);
}

TEST_F(TestConcurrentBlockingQueueMt, mpsc)
{
    run_test(5, 1);
}

TEST_F(TestConcurrentBlockingQueueMt, spmc)
{
    run_test(1, 5);
}

TEST_F(TestConcurrentBlockingQueueMt, mpmc)
{
    run_test(5, 5);
}

TEST_F(TestConcurrentBlockingQueueMt, clear_wakes_blocked_producer)
{
    queue_ = std::make_shared<ConcurrentBlockingQueue<TestEntry>>(1);
    ASSERT_TRUE(queue_->enqueue(TestEntry(0)));

    std::atomic<bool> enqueued{false};
    const auto start = std::chrono::steady_clock::now();
    std::thread producer(
        [this, &enqueued]() { enqueued = queue_->enqueue_wait_for(TestEntry(1), 2000); });

    sleep_ms(20);
    queue_->clear();
    producer.join();

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::steady_clock::now() - start)
                             .count();
    EXPECT_TRUE(enqueued.load());
    EXPECT_LT(elapsed, 1000);
    EXPECT_EQ(queue_->size(), 1U);
}

namespace {
struct CountedEntry {
    static inline int32_t alive = 0;

    explicit CountedEntry(const int32_t v) : value(v) { ++alive; }
    CountedEntry(const CountedEntry& other) : value(other.value) { ++alive; }
    CountedEntry(CountedEntry&& other) noexcept : value(other.value) { ++alive; }
    CountedEntry& operator=(const CountedEntry& other) = default;
    CountedEntry& operator=(CountedEntry&& other) noexcept
    {
        value = other.value;
        return *this;
    }
    ~CountedEntry() { --alive; }

    int32_t value;
};
}  // namespace

TEST_F(TestConcurrentBlockingQueueMt, non_trivial_entry_lifecycle)
{
    CountedEntry::alive = 0;
    {
        ConcurrentBlockingQueue<CountedEntry> queue(2);
        ASSERT_TRUE(queue.enqueue(CountedEntry(1)));
        ASSERT_TRUE(queue.enqueue(CountedEntry(2)));
        queue.enqueue_overrun(CountedEntry(3));
        EXPECT_EQ(queue.size(), 2U);
        queue.clear();
        EXPECT_EQ(CountedEntry::alive, 0);
    }
    EXPECT_EQ(CountedEntry::alive, 0);
}

}  // namespace test::test_container::test_concurrent_queue
