/**
 * @file concurrent_blocking_queue.hpp
 * @brief 线程安全并发阻塞队列。
 */
#ifndef ORIGIN_CONTAINER_CONCURRENT_BLOCKING_QUEUE_HPP
#define ORIGIN_CONTAINER_CONCURRENT_BLOCKING_QUEUE_HPP

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/container/blocking_queue.hpp"

namespace origin::container {

constexpr uint32_t kConcurrentBlockingQueueDefaultTimeout = 200;
constexpr uint32_t kConcurrentBlockingQueueDefaultCapacity = 1024;

/**
 * @brief 线程安全队列：在 BlockingQueue 外组合互斥锁和条件变量。
 *
 * 所有对 queue_ 的访问都必须持有 queue_mtx_；`*_try` 系列抢锁失败立即返回 false，
 * 其余接口使用阻塞锁。BlockingQueue 自身不加锁，不能直接暴露给多线程使用。
 */
template <typename T>
class ConcurrentBlockingQueue {
public:
    ConcurrentBlockingQueue() : queue_(BlockingQueue<T>(kConcurrentBlockingQueueDefaultCapacity)) {}

    explicit ConcurrentBlockingQueue(size_t capacity) : queue_(capacity) {}

    ~ConcurrentBlockingQueue() = default;

    /**
     * @brief 非阻塞单个入队。
     *        队列满，则覆盖队首的元素。
     *
     * @param item 等待入队的元素
     */
    void enqueue_overrun(T item)
    {
        {
            std::lock_guard<std::mutex> lock(queue_mtx_);
            queue_.enqueue_overrun(std::move(item));
        }
        pop_cv_.notify_one();
    }

    /**
     * @brief 单个入队。
     *        队列满，则放弃入队。
     *
     * @param item 等待入队的元素。
     * @return true 元素入队成功。
     * @return false 元素入队失败。
     */
    bool enqueue(T item)
    {
        bool is_pushed = false;
        {
            std::lock_guard<std::mutex> lock(queue_mtx_);
            is_pushed = queue_.enqueue(std::move(item));
        }

        if (is_pushed) {
            pop_cv_.notify_one();
        } else {
            ++discard_counter_;
        }
        return is_pushed;
    }

    /**
     * @brief 单个出队，并移除队首元素。
     *
     * @param item 待出队的元素。
     * @return true 出队成功。
     * @return false 队列为空。
     */
    bool dequeue(T& item)
    {
        {
            // 访问 queue_ 前必须持有 queue_mtx_，保证 empty()/dequeue() 是原子操作。
            std::unique_lock<std::mutex> lock(queue_mtx_);

            if (queue_.empty()) {
                return false;
            }
            queue_.dequeue(item);
        }
        // 出队释放了一个槽位，唤醒可能因队列满而等待的生产者。
        push_cv_.notify_one();

        return true;
    }

    /**
     * @brief 阻塞单个入队。
     *        队列不满时立即入队；
     *        队列满时，阻塞当前线程，直到队列有空闲。
     *
     * @param item 待入队的元素
     */
    void enqueue_wait(T item)
    {
        {
            std::unique_lock<std::mutex> lock(queue_mtx_);
            push_cv_.wait(lock, [this]() -> bool { return !queue_.full(); });
            queue_.enqueue(std::move(item));
        }
        pop_cv_.notify_one();
    }

    /**
     * @brief 阻塞单个出队。
     *        队列非空时立即出队；
     *        队列空时，阻塞当前线程，直到队列有数据。
     *
     * @param item 待出队的元素。
     */
    void dequeue_wait(T& item)
    {
        {
            std::unique_lock<std::mutex> lock(queue_mtx_);
            pop_cv_.wait(lock, [this]() -> bool { return !queue_.empty(); });
            queue_.dequeue(item);
        }
        push_cv_.notify_one();
    }

    /**
     * @brief 超时单个入队。
     *        队列不满时立即入队；
     *        队列满时，阻塞线程直到「队列空闲」或「超时时间到」。
     *
     * @param item 待入队的元素。
     * @param duration_ms 最大阻塞时间。
     * @return true 入队成功。
     * @return false 超时入队失败。
     */
    bool enqueue_wait_for(T item, uint32_t duration_ms = kConcurrentBlockingQueueDefaultTimeout)
    {
        {
            std::unique_lock<std::mutex> lock(queue_mtx_);

            if (!push_cv_.wait_for(lock, std::chrono::milliseconds(duration_ms), [this]() -> bool {
                    return !queue_.full();
                })) {
                return false;
            }
            queue_.enqueue(std::move(item));
        }
        pop_cv_.notify_one();
        return true;
    }

    /**
     * @brief 超时单个出队，并移除队首元素。
     *        队列非空时立即出队；
     *        队列空时，阻塞线程直到「队列有数据」或「超时时间到」。
     *
     * @param item 待出队元素
     * @param duration_ms 最大阻塞时间
     * @return true 出队成功
     * @return false 超时失败
     */
    bool dequeue_wait_for(T& item, uint32_t duration_ms = kConcurrentBlockingQueueDefaultTimeout)
    {
        {
            std::unique_lock<std::mutex> lock(queue_mtx_);

            if (!pop_cv_.wait_for(lock, std::chrono::milliseconds(duration_ms), [this]() -> bool {
                    return !queue_.empty();
                })) {
                ORIGIN_DEBUG_DBG("Dequeue timeout.");
                return false;
            }

            queue_.dequeue(item);
        }
        push_cv_.notify_one();
        return true;
    }

    /**
     * @brief 尝试入队。
     *
     * @param item 待入队元素。
     * @return true 入队成功。
     * @return false 入队失败。(抢锁失败或队列已满)
     */
    bool enqueue_try(T item)
    {
        bool result = false;
        {
            std::unique_lock<std::mutex> lock(queue_mtx_, std::try_to_lock);
            if (!lock.owns_lock()) {
                return false;
            }
            result = queue_.enqueue(std::move(item));
        }
        if (result) {
            pop_cv_.notify_one();
        }
        return result;
    }

    /**
     * @brief 单个出队，并移除队首元素。
     *
     * @param item 待出队的元素。
     * @return true 出队成功。
     * @return false 抢锁失败或队列为空。
     */
    bool dequeue_try(T& item)
    {
        bool dequeued = false;
        {
            // try_to_lock 失败时立即返回，不能在没有锁的情况下 empty()/dequeue()。
            std::unique_lock<std::mutex> lock(queue_mtx_, std::try_to_lock);
            if (!lock.owns_lock()) {
                return false;
            }

            if (queue_.empty()) {
                return false;
            }
            // 抢锁成功且队列非空时只出队一次。
            dequeued = queue_.dequeue(item);
        }

        if (dequeued) {
            push_cv_.notify_one();
        }
        return dequeued;
    }

    [[nodiscard]] size_t discard_counter() const { return discard_counter_; }

    size_t overrun_counter()
    {
        std::lock_guard lock(queue_mtx_);
        return queue_.overrun_counter();
    }

    size_t size()
    {
        std::lock_guard lock(queue_mtx_);
        return queue_.size();
    }

    bool empty()
    {
        std::lock_guard lock(queue_mtx_);
        return queue_.empty();
    }

    bool full()
    {
        std::lock_guard lock(queue_mtx_);
        return queue_.full();
    }

    [[nodiscard]] size_t capacity() const { return queue_.capacity(); }

    /**
     * @brief 返回队首偏移 idx 处元素的拷贝。
     * @details 持锁读取并拷贝，返回后即使其他线程覆盖/移除该位置也不影响结果。
     * @note 需要 T 可拷贝；拷贝成本由调用方承担。只读访问请优先使用本接口。
     * @throw std::out_of_range idx 越界时抛出。
     */
    T operator[](size_t idx)
    {
        std::lock_guard lock(queue_mtx_);
        throw_if_out_of_range(idx);
        return queue_.at(idx);
    }

    /**
     * @brief 返回队首偏移 idx 处元素的拷贝。
     * @details 持锁读取并拷贝，返回后即使其他线程覆盖/移除该位置也不影响结果。
     * @note 需要 T 可拷贝；拷贝成本由调用方承担。
     * @throw std::out_of_range idx 越界时抛出。
     */
    T at(size_t idx)
    {
        std::lock_guard lock(queue_mtx_);
        throw_if_out_of_range(idx);
        return queue_.at(idx);
    }

    void clear()
    {
        {
            std::lock_guard lock(queue_mtx_);
            queue_.clear();
        }
        // clear 同时释放元素和空位，唤醒等待数据的消费者和等待空间的生产者。
        pop_cv_.notify_all();
        push_cv_.notify_all();
    }

private:
    void throw_if_out_of_range(size_t idx) const
    {
        if (idx >= queue_.size()) {
            std::string errmsg =
                std::format("Out of range. idx: {}, queue size: {}.", idx, queue_.size());
            ORIGIN_DEBUG_ERROR(errmsg);
            throw std::out_of_range(errmsg);
        }
    }

private:
    BlockingQueue<T> queue_;
    std::mutex queue_mtx_;             // 保护 queue_ 及对其的所有读写
    std::condition_variable pop_cv_;   // 等待数据
    std::condition_variable push_cv_;  // 等待空位
    std::atomic<size_t> discard_counter_ = 0;
};
}  // namespace origin::container

#endif  // ORIGIN_CONTAINER_CONCURRENT_BLOCKING_QUEUE_HPP
