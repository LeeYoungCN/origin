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
constexpr uint32_t MAX_NUM = 2048;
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
    std::shared_ptr<ConcurrentBlockingQueue<TestEntry>> _queue;
    std::vector<std::thread> _threads;
    uint32_t _producerCnt = 0;
    std::atomic<bool> _isRunning = true;

    uint32_t _totalProduceItemCnt = 0;
    std::atomic<uint32_t> _totalConsumeItemCnt = 0;
    std::map<ThreadId, std::vector<TestEntry>> _itemMap;
    std::mutex _mapMtx;

protected:
    void ProducerLoop();
    void ConsumerLoopWait();
    void ConsumerLoopWaitFor();
    void StartThread(uint32_t producerCnt, uint32_t consumerCnt);
    void WaitFinish();
    void TestResult();
    void RunTest(uint32_t producerCnt,
                 uint32_t consumerCnt,
                 uint32_t capacity = CONCURRENT_BLOCKING_QUEUE_DEFAULT_CAPACITY);
};

void TestConcurrentBlockingQueueMt::TearDown()
{
    for (auto& t : _threads) {
        t.join();
    }
}

void TestConcurrentBlockingQueueMt::ProducerLoop()
{
    ORIGIN_DEBUG_TRACE("Producer thread start. curr: {}, max: {}.",
                      _totalConsumeItemCnt.load(),
                      _totalProduceItemCnt);
    for (uint32_t i = 0; i < MAX_NUM; ++i) {
        _queue->enqueue_wait(TestEntry(i));
    }
    ORIGIN_DEBUG_TRACE("Producer thread finish. curr: {}, max: {}.",
                      _totalConsumeItemCnt.load(),
                      _totalProduceItemCnt);
}

void TestConcurrentBlockingQueueMt::ConsumerLoopWait()
{
    ORIGIN_DEBUG_TRACE("Consumer thread start. Curr total consume: {}, max: {}.",
                      _totalConsumeItemCnt.load(),
                      _totalProduceItemCnt);
    [[maybe_unused]] uint32_t dequeueItemCnt = 0;
    while (_totalConsumeItemCnt < _totalProduceItemCnt) {
        std::lock_guard lock(_mapMtx);
        TestEntry entry;
        _queue->dequeue_wait(entry);
        _itemMap[entry.tid].emplace_back(entry);
        ++_totalConsumeItemCnt;
        ++dequeueItemCnt;
    }
    ORIGIN_DEBUG_TRACE("Consumer thread finish. thread consume: {}, max: {}.",
                      dequeueItemCnt,
                      _totalProduceItemCnt);
}

void TestConcurrentBlockingQueueMt::ConsumerLoopWaitFor()
{
    ORIGIN_DEBUG_TRACE("Consumer thread start. curr total consume: {}, max: {}.",
                      _totalConsumeItemCnt.load(),
                      _totalProduceItemCnt);
    [[maybe_unused]] uint32_t threadConsumeItemCnt = 0;
    while (_isRunning) {
        std::lock_guard lock(_mapMtx);
        TestEntry entry;
        if (_queue->dequeue_wait_for(entry)) {
            _itemMap[entry.tid].emplace_back(entry);
            ++_totalConsumeItemCnt;
            ++threadConsumeItemCnt;
        }
    }
    ORIGIN_DEBUG_TRACE("Consumer thread finish. thread consume: {}, max: {}.",
                      threadConsumeItemCnt,
                      _totalProduceItemCnt);
}

void TestConcurrentBlockingQueueMt::StartThread(uint32_t producerCnt, uint32_t consumerCnt)
{
    for (uint32_t i = 0; i < producerCnt; i++) {
        _threads.emplace_back(&TestConcurrentBlockingQueueMt::ProducerLoop, this);
    }

    if (producerCnt > 1) {
        for (uint32_t i = 0; i < consumerCnt; i++) {
            _threads.emplace_back(&TestConcurrentBlockingQueueMt::ConsumerLoopWaitFor, this);
        }
    } else {
        _threads.emplace_back(&TestConcurrentBlockingQueueMt::ConsumerLoopWait, this);
    }
}

void TestConcurrentBlockingQueueMt::WaitFinish()
{
    while (_totalConsumeItemCnt < _totalProduceItemCnt) {
        sleep_ms(1);
    }
    _isRunning = false;
}

void TestConcurrentBlockingQueueMt::TestResult()
{
    EXPECT_EQ(_itemMap.size(), _producerCnt);
    for (auto& [tid, entries] : _itemMap) {
        EXPECT_EQ(entries.size(), MAX_NUM);
        for (uint32_t i = 0; i < entries.size(); i++) {
            EXPECT_EQ(entries[i].tid, tid);
            EXPECT_EQ(entries[i].num, i);
        }
    }
}

void TestConcurrentBlockingQueueMt::RunTest(uint32_t producerCnt,
                                            uint32_t consumerCnt,
                                            uint32_t capacity)
{
    _producerCnt = producerCnt;
    _totalProduceItemCnt = producerCnt * MAX_NUM;
    _totalConsumeItemCnt = 0;
    _queue = std::make_shared<ConcurrentBlockingQueue<TestEntry>>(capacity);
    StartThread(producerCnt, consumerCnt);
    WaitFinish();
    TestResult();
}

TEST_F(TestConcurrentBlockingQueueMt, SPSC)
{
    RunTest(1, 1);
}

TEST_F(TestConcurrentBlockingQueueMt, MPSC)
{
    RunTest(5, 1);
}

TEST_F(TestConcurrentBlockingQueueMt, SPMC)
{
    RunTest(1, 5);
}

TEST_F(TestConcurrentBlockingQueueMt, MPMC)
{
    RunTest(5, 5);
}

TEST_F(TestConcurrentBlockingQueueMt, clear_wakes_blocked_producer)
{
    _queue = std::make_shared<ConcurrentBlockingQueue<TestEntry>>(1);
    ASSERT_TRUE(_queue->enqueue(TestEntry(0)));

    std::atomic<bool> enqueued{false};
    const auto start = std::chrono::steady_clock::now();
    std::thread producer(
        [this, &enqueued]() { enqueued = _queue->enqueue_wait_for(TestEntry(1), 2000); });

    sleep_ms(20);
    _queue->clear();
    producer.join();

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::steady_clock::now() - start)
                             .count();
    EXPECT_TRUE(enqueued.load());
    EXPECT_LT(elapsed, 1000);
    EXPECT_EQ(_queue->size(), 1U);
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
