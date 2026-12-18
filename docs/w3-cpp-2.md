
# W3-C++-2：实现有界阻塞队列

## 1. 实验目标

实现支持容量限制、生产者阻塞、消费者阻塞和关闭机制的线程安全有界队列。

## 2. 实现文件

- include/bounded_queue.hpp
- labs/w03/queue_test.cpp
- CMakeLists.txt

## 3. 核心接口

- BoundedQueue(capacity)
- push(T value)
- pop()
- close()
- capacity()
- size()
- is_closed()

## 4. 实现原理

使用 std::mutex 保护共享状态。

使用 std::condition_variable 实现生产者和消费者等待。

生产者在队列满时等待 not_full。

消费者在队列空时等待 not_empty。

关闭队列时设置 closed_，并使用 notify_all 唤醒所有等待线程。

关闭后允许消费者排空剩余数据。

队列关闭且排空后，pop 返回 std::nullopt。

关闭后的 push 返回 false。

零容量构造抛出 std::invalid_argument。

## 5. 测试项目

T1：正常 push/pop。
T2：容量限制。
T3：生产者阻塞。
T4：消费者阻塞。
T5：关闭唤醒生产者。
T6：关闭唤醒消费者。
T7：关闭后排空。
T8：零容量异常。

## 6. 实际运行环境

WSL Ubuntu
C++17
Linux G++
CMake
Unix Makefiles
Threads

## 7. 实际验收结果

CMake 配置：PASS
队列目标编译：PASS
队列独立运行：PASS
队列测试：1/1 PASS
完整工程构建：PASS
完整 CTest：13/13 PASS

完整 CTest 总耗时：0.56 秒。

## 8. 已知限制

阻塞测试使用 future 和时间窗口检查。
线程启动通知不能严格证明线程已经进入条件变量内部等待。

## 9. 后续学习

- 研究多生产者、多消费者场景。
- 研究异常情况下的线程安全。
- 研究队列关闭与音视频解码线程停止的集成。
- 将有界队列应用于音视频数据背压。

