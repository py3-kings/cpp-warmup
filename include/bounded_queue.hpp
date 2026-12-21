
#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

template <typename T>
class BoundedQueue {
public:
    // 构造函数：容量必须大于 0
    explicit BoundedQueue(std::size_t capacity)
        : capacity_(capacity) {
        if (capacity_ == 0) {
            throw std::invalid_argument(
                "BoundedQueue capacity must be > 0"
            );
        }
    }

    // 生产者：队列满时阻塞
    // 队列关闭时返回 false
    bool push(T value) {
        std::unique_lock<std::mutex> lock(mutex_);

        not_full_.wait(lock, [this] {
            return closed_ || queue_.size() < capacity_;
        });

        if (closed_) {
            return false;
        }

        queue_.push_back(std::move(value));

        not_empty_.notify_one();

        return true;
    }

    // 消费者：队列空时阻塞
    // 队列关闭且排空时返回 nullopt
    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(mutex_);

        not_empty_.wait(lock, [this] {
            return closed_ || !queue_.empty();
        });

        if (queue_.empty()) {
            return std::nullopt;
        }

        T value = std::move(queue_.front());

        queue_.pop_front();

        not_full_.notify_one();

        return value;
    }

    // 停止队列，唤醒所有等待线程
void stop() {
    {
        // TODO 1：使用 lock_guard 获取 mutex_
        std::lock_guard<std::mutex> lock(mutex_);

        // TODO 2：将共享停止标记 closed_ 设置为 true
        closed_ = true;
    }

    // TODO 3：通知所有等待数据的消费者
    not_empty_.notify_all();

    // TODO 4：通知所有等待空间的生产者
    not_full_.notify_all();
}

// 兼容 w3-cpp-2 的关闭接口
void close() {
    // TODO 5：调用统一的停止接口 stop()
    stop();
}

    // 查询固定容量
    std::size_t capacity() const {
        return capacity_;
    }

    // 查询当前元素数量
    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);

        return queue_.size();
    }

    // 查询关闭状态
    bool is_closed() const {
        std::lock_guard<std::mutex> lock(mutex_);

        return closed_;
    }

// 查询停止状态
bool is_stopped() const {
    // TODO 6：复用已有 is_closed() 查询接口
    return is_closed();
}

private:
    // 固定容量
    const std::size_t capacity_;

    // 保护所有共享状态
    mutable std::mutex mutex_;

    // 消费者等待条件
    std::condition_variable not_empty_;

    // 生产者等待条件
    std::condition_variable not_full_;

    // FIFO 容器
    std::deque<T> queue_;

    // 关闭标志
    bool closed_ = false;
};

