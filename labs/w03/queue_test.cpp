
#include "bounded_queue.hpp"

#include <chrono>
#include <future>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

using namespace std::chrono_literals;

// 独立测试检查函数，不受 NDEBUG 影响
void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("FAIL: " + message);
    }
}

int main() {
    using namespace std::chrono_literals;

    try {
        // ========================================
        // T1：正常 push/pop 测试
        // ========================================
        {
            BoundedQueue<int> q(2);

            check(q.capacity() == 2, "capacity");
            check(q.size() == 0, "initial size");
            check(!q.is_closed(), "initial closed state");

            check(q.push(1), "push 1");
            check(q.push(2), "push 2");

            check(q.size() == 2, "size after push");

            auto v1 = q.pop();
            auto v2 = q.pop();

            check(v1.has_value() && *v1 == 1, "FIFO first");
            check(v2.has_value() && *v2 == 2, "FIFO second");

            check(q.size() == 0, "size after pop");
        }

        std::cout << "T1 PASS: normal push/pop\n";

        // ========================================
        // T2：容量限制测试
        // ========================================
        {
            BoundedQueue<int> q(2);

            check(q.push(10), "capacity push 10");
            check(q.push(20), "capacity push 20");

            check(q.size() == 2, "queue reaches capacity");
            check(q.size() <= q.capacity(), "capacity limit");
        }

        std::cout << "T2 PASS: capacity limit\n";

        // ========================================
        // T3：生产者阻塞测试
        // ========================================
        {
            BoundedQueue<int> q(1);

            check(q.push(1), "initial producer push");

            std::promise<void> started;
            auto started_future = started.get_future();

            auto producer = std::async(
                std::launch::async,
                [&q, &started] {
                    started.set_value();
                    return q.push(2);
                }
            );

            check(
                started_future.wait_for(1s)
                    == std::future_status::ready,
                "producer started"
            );

            bool blocked =
                producer.wait_for(100ms)
                == std::future_status::timeout;

            // 腾出空间，确保异步任务可以退出
            auto v = q.pop();

            check(v.has_value() && *v == 1, "producer unblock pop");

            bool result = producer.get();

            check(blocked, "producer should block when full");
            check(result, "producer push after space available");

            auto v2 = q.pop();

            check(v2.has_value() && *v2 == 2, "producer inserted value");
        }

        std::cout << "T3 PASS: producer blocking\n";

        // ========================================
        // T4：消费者阻塞测试
        // ========================================
        {
            BoundedQueue<int> q(2);

            std::promise<void> started;
            auto started_future = started.get_future();

            auto consumer = std::async(
                std::launch::async,
                [&q, &started] {
                    started.set_value();
                    return q.pop();
                }
            );

            check(
                started_future.wait_for(1s)
                    == std::future_status::ready,
                "consumer started"
            );

            bool blocked =
                consumer.wait_for(100ms)
                == std::future_status::timeout;

            // 插入数据，唤醒消费者
            check(q.push(42), "consumer unblock push");

            auto result = consumer.get();

            check(blocked, "consumer should block when empty");
            check(
                result.has_value() && *result == 42,
                "consumer receives value"
            );
        }

        std::cout << "T4 PASS: consumer blocking\n";

        // ========================================
        // T5：close 唤醒生产者测试
        // ========================================
        {
            BoundedQueue<int> q(1);

            check(q.push(1), "close producer initial push");

            std::promise<void> started;
            auto started_future = started.get_future();

            auto producer = std::async(
                std::launch::async,
                [&q, &started] {
                    started.set_value();
                    return q.push(2);
                }
            );

            check(
                started_future.wait_for(1s)
                    == std::future_status::ready,
                "close producer started"
            );

            bool blocked =
                producer.wait_for(100ms)
                == std::future_status::timeout;

            q.close();

            bool result = producer.get();

            check(blocked, "producer blocked before close");
            check(!result, "producer returns false after close");
            check(q.is_closed(), "queue closed");
        }

        std::cout << "T5 PASS: close wakes producer\n";

        // ========================================
        // T6：close 唤醒消费者测试
        // ========================================
        {
            BoundedQueue<int> q(2);

            std::promise<void> started;
            auto started_future = started.get_future();

            auto consumer = std::async(
                std::launch::async,
                [&q, &started] {
                    started.set_value();
                    return q.pop();
                }
            );

            check(
                started_future.wait_for(1s)
                    == std::future_status::ready,
                "close consumer started"
            );

            bool blocked =
                consumer.wait_for(100ms)
                == std::future_status::timeout;

            q.close();

            auto result = consumer.get();

            check(blocked, "consumer blocked before close");
            check(!result.has_value(), "consumer returns nullopt");
        }

        std::cout << "T6 PASS: close wakes consumer\n";

        // ========================================
        // T7：关闭后排空测试
        // ========================================
        {
            BoundedQueue<int> q(3);

            check(q.push(1), "drain push 1");
            check(q.push(2), "drain push 2");

            q.close();

            check(q.is_closed(), "drain queue closed");

            auto a = q.pop();
            auto b = q.pop();
            auto c = q.pop();

            check(a.has_value() && *a == 1, "drain first");
            check(b.has_value() && *b == 2, "drain second");
            check(!c.has_value(), "drain returns nullopt");

            check(!q.push(3), "push rejected after close");
            check(q.size() == 0, "drain leaves empty queue");
        }

        std::cout << "T7 PASS: drain after close\n";

        // ========================================
        // T8：零容量异常测试
        // ========================================
        {
            bool threw = false;

            try {
                BoundedQueue<int> q(0);
            } catch (const std::invalid_argument&) {
                threw = true;
            }

            check(threw, "zero capacity throws invalid_argument");
        }

        std::cout << "T8 PASS: zero capacity exception\n";

        std::cout << "ALL TESTS PASSED\n";

        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

