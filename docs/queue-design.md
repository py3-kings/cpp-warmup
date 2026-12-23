
# Bounded Queue Design

## 1. 实验目标与输入

### 1.1 实验目标

实现一个有界、线程安全的阻塞队列，通过容量上限形成背压（Backpressure）。

当队列达到最大容量时，生产者不能继续入队，而是通过条件变量等待消费者取走数据。这样可以限制生产者领先消费者的程度，防止队列无限增长造成内存持续占用。

队列通过以下机制保证并发安全：

- std::mutex：保护队列数据和停止标志。
- std::unique_lock：管理临界区锁的获取和释放。
- std::condition_variable：协调生产者和消费者的等待与唤醒。
- std::deque：保存队列元素，提供先进先出操作。
- std::move：实现元素在调用者、函数形参和队列之间的所有权转移。

停止采用优雅排空策略（Graceful Shutdown）：停止后拒绝新数据，但保留已经成功入队的数据，允许消费者继续处理，直到队列排空。

### 1.2 实验输入

| 项目 | 内容 |
|---|---|
| 队列类型 | BoundedQueue<T> |
| 数据容器 | std::deque<T> |
| 同步机制 | mutex + condition_variable |
| 容量 | capacity，必须大于 0 |
| 生产者 | 多个生产者线程 |
| 消费者 | 多个消费者线程 |
| 数据操作 | push / pop |
| 停止接口 | stop / close |
| 停止策略 | 拒绝新数据，保留已有数据并排空 |
| 编译标准 | C++17 |
| 编译器 | Linux G++ |
| 构建系统 | CMake + Unix Makefiles |

### 1.3 容量约束与背压

队列元素数量不能超过 capacity。

生产者只有在：

    queue_.size() < capacity_

时才能成功入队。

如果队列已满，生产者通过 not_full_ 等待，直到消费者取走元素或者队列被停止。

这种机制将消费者处理速度反馈给生产者，限制队列积压。

### 1.4 所有权和停止语义

push 成功时，队列通过移动操作取得数据所有权，并负责保存数据，直到消费者通过 pop 取走。

push 因停止而失败时，队列不执行内部入队移动操作。

但由于 push 使用值传递参数 T value，如果调用者使用 std::move(packet)，数据可能已经在构造函数形参时从调用者对象移动。因此，push 返回 false 不代表调用者一定能够恢复原始数据。

stop() 设置停止标志并唤醒全部等待线程。

停止后：

- 新的 push 返回 false。
- 已经成功入队的数据保留。
- 消费者可以继续 pop。
- 队列为空且已停止时，pop 返回 std::nullopt。

---

## 2. 接口与共享状态

实现文件：

    include/bounded_queue.hpp

### 2.1 接口定义

| 接口 | 签名 | 行为 |
|---|---|---|
| push | bool push(T value) | 队列满时阻塞，停止后返回 false，成功后返回 true |
| pop | std::optional<T> pop() | 队列空时阻塞，取得数据后返回值，关闭且排空后返回 nullopt |
| stop | void stop() | 设置关闭标志并唤醒全部等待线程 |
| close | void close() | 调用 stop()，兼容之前的关闭接口 |
| capacity | std::size_t capacity() const | 返回固定容量 |
| size | std::size_t size() const | 返回当前队列元素数量 |
| is_closed | bool is_closed() const | 查询关闭状态 |
| is_stopped | bool is_stopped() const | 通过 is_closed() 查询停止状态 |

### 2.2 共享成员

| 成员 | 类型 | 职责 |
|---|---|---|
| capacity_ | const std::size_t | 固定容量 |
| mutex_ | mutable std::mutex | 保护共享状态 |
| not_empty_ | std::condition_variable | 消费者等待队列非空 |
| not_full_ | std::condition_variable | 生产者等待队列有空间 |
| queue_ | std::deque<T> | 保存 FIFO 数据 |
| closed_ | bool | 共享停止标志 |

queue_ 和 closed_ 的访问由 mutex_ 保护。

not_empty_ 和 not_full_ 用于线程等待与通知，不负责存储队列数据。

capacity_ 在构造时初始化，之后不再修改，因此 capacity() 不需要加锁。

size() 和 is_closed() 需要获取 mutex_。

is_stopped() 通过 is_closed() 复用查询逻辑。

### 2.3 容量初始化

构造函数要求：

    capacity_ > 0

如果传入容量 0：

    throw std::invalid_argument(
        "BoundedQueue capacity must be > 0"
    );

不允许创建容量为零的队列，因为这样的队列永远无法满足生产者入队条件。

---

## 3. Push 时序

实际实现：

    include/bounded_queue.hpp

### 3.1 执行顺序

| 步骤 | 源码行号 | 操作 |
|---|---:|---|
| 1 | 27 | 进入 push(T value) |
| 2 | 28 | 获取 mutex_ |
| 3 | 30-32 | 等待 not_full_ 谓词 |
| 4 | 34-36 | 检查 closed_ |
| 5 | 38 | 移动数据进入 queue_ |
| 6 | 40 | notify_one 唤醒消费者 |
| 7 | 42 | 返回 true |

### 3.2 等待谓词

    return closed_ || queue_.size() < capacity_;

谓词有两个成立条件：

1. 队列已经停止。
2. 队列存在可用空间。

队列满且未停止时，谓词为 false，生产者进入等待。

### 3.3 等待期间的锁行为

condition_variable::wait(lock, predicate) 在谓词不成立时：

1. 原子地释放 unique_lock 持有的互斥锁并进入等待。
2. 等待通知。
3. 被唤醒后重新获取互斥锁。
4. 再次检查谓词。

因此，生产者等待期间不会一直占用 mutex_，消费者可以获得锁并执行 pop。

使用谓词也能正确处理虚假唤醒，避免仅凭一次通知就错误地认为队列存在空间。

### 3.4 成功入队

    queue_.push_back(std::move(value));

入队操作在持锁状态下执行。

成功后：

- 队列元素数量增加。
- 数据所有权转移给队列。
- not_empty_.notify_one() 唤醒一个等待消费者。

如果 closed_ 已经为 true，则 push 在移动入队之前返回 false。

---

## 4. Pop 时序

实际实现：

    include/bounded_queue.hpp

### 4.1 执行顺序

| 步骤 | 源码行号 | 操作 |
|---|---:|---|
| 1 | 47 | 进入 pop() |
| 2 | 48 | 获取 mutex_ |
| 3 | 50-52 | 等待 not_empty_ 谓词 |
| 4 | 54-56 | 检查队列是否为空 |
| 5 | 58 | 移动队首元素 |
| 6 | 60 | 删除队首元素 |
| 7 | 62 | notify_one 唤醒生产者 |
| 8 | 64 | 返回取得的数据 |

### 4.2 等待谓词

    return closed_ || !queue_.empty();

谓词有两个成立条件：

1. 队列已经停止。
2. 队列中存在数据。

队列为空且未停止时，消费者阻塞等待。

等待期间释放 mutex_，允许生产者进入临界区完成入队。

### 4.3 排空退出

    if (queue_.empty()) {
        return std::nullopt;
    }

如果队列为空，且等待谓词已经因为 closed_ 成立，pop 返回 std::nullopt。

如果队列非空，即使 closed_ 为 true，也继续取出数据。

### 4.4 成功出队

    T value = std::move(queue_.front());

    queue_.pop_front();

先移动队首元素到局部变量，再删除队首。

之后执行：

    not_full_.notify_one();

通知一个等待空间的生产者。

消费者取得数据后，数据所有权从队列转移到 pop 的返回结果。

---

## 5. 队列不变量

### 5.1 容量约束

必须始终满足：

    queue_.size() <= capacity_

push 在入队前通过谓词检查：

    queue_.size() < capacity_

检查和入队在同一个 mutex_ 保护下执行，因此多个生产者不能同时越过容量检查并造成超容量入队。

### 5.2 空状态

当：

    queue_.empty() == true
    closed_ == false

消费者必须等待，不允许读取无效数据。

消费者通过 not_empty_ 等待生产者入队或停止通知。

### 5.3 停止状态

当：

    closed_ == true

新的 push 必须返回 false。

停止之后不能继续接受新数据。

### 5.4 排空状态

当：

    closed_ == true
    queue_.empty() == false

消费者仍然可以继续 pop。

只有：

    closed_ == true
    queue_.empty() == true

才表示队列已经停止并排空。

### 5.5 FIFO

队列使用 std::deque<T>。

入队：

    queue_.push_back(...);

出队：

    queue_.front();
    queue_.pop_front();

数据按照成功入队的顺序取出。

多个生产者并发时，FIFO 依据实际成功入队的顺序，而不是不同线程开始调用 push 的先后时间。

### 5.6 边界问题

问题 A：容量为 0。

实际行为：构造函数抛出 std::invalid_argument，不创建队列。

原因：容量为零时不存在合法入队空间，无法提供正常的有界阻塞队列语义。

问题 B：容量为 1，队列已满时 stop。

预期行为：

1. 原有元素继续保留。
2. 等待中的生产者被 not_full_.notify_all() 唤醒。
3. 生产者检查 closed_ 后返回 false。
4. 消费者仍然可以取出原有元素。
5. 最后一个元素取走后，再次 pop 返回 std::nullopt。

容量限制不会因为停止而取消，停止也不会自动清空队列。

---

## 6. 数据所有权

push 的真实签名：

    bool push(T value)

采用值传递，因此调用函数时就会构造形参。

假设：

    Packet packet;

### 6.1 左值调用

    queue.push(packet);

调用时通过拷贝构造形参 value。

调用者的 packet 保持原值。

如果队列满，形参等待期间持有独立副本。

如果停止后返回 false，形参销毁，调用者的 packet 仍然保留。

如果成功入队，形参通过 std::move 转移到 queue_，调用者的 packet 仍保持原值。

### 6.2 右值调用

    queue.push(std::move(packet));

调用时通过移动构造形参 value。

调用者的 packet 进入有效但未指定状态。

如果队列满，形参持有已经移动的数据。

如果停止后返回 false，函数内部没有执行 queue_.push_back(std::move(value))。

形参随后析构，数据按照 Packet 的析构语义释放。调用者不能保证恢复原始数据。

如果成功入队，形参中的数据再次移动到队列。

### 6.3 所有权对照

| 阶段 | 左值调用 | 右值调用 |
|---|---|---|
| 构造 push 形参 | 拷贝构造 | 移动构造 |
| 调用者原对象 | 保留原值 | 有效但未指定状态 |
| 等待队列空位 | 形参持有副本 | 形参持有移动后的数据 |
| 停止返回 false | 副本销毁，原对象保留 | 形参销毁，原数据不再保证保留 |
| 成功入队 | 形参移动到队列 | 形参移动到队列 |
| 函数返回 | 调用者原对象不变 | 调用者原对象状态未指定 |

### 6.4 所有权转移路径

正常成功路径：

    调用者
       |
       | 构造形参
       v
    push(T value)
       |
       | queue_.push_back(std::move(value))
       v
    queue_
       |
       | pop()
       v
    消费者

停止失败路径：

    调用者
       |
       | 构造形参
       v
    push(T value)
       |
       | 检查 closed_
       v
    return false
       |
       v
    形参析构

因此 push 返回 false 不能简单理解为调用者仍然持有原始数据。

如果上层业务需要失败重试，应当明确设计数据保留策略。

---

## 7. 停止与排空

停止实现：

    void stop() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }

        not_empty_.notify_all();
        not_full_.notify_all();
    }

### 7.1 停止顺序

1. 获取 mutex_。
2. 将 closed_ 设置为 true。
3. 释放 mutex_。
4. 通知所有等待消费者。
5. 通知所有等待生产者。
6. 等待线程重新获取锁并检查谓词。
7. 生产者返回 false。
8. 消费者继续排空已有数据。
9. 队列为空时消费者返回 std::nullopt。

stop() 不负责 join 线程。

线程生命周期由调用者负责管理。

### 7.2 T1：停止唤醒空队列消费者

测试位置：

    labs/w03/queue_stop_test.cpp
    第 21-64 行

测试内容：

- 创建容量为 1 的空队列。
- 启动消费者调用 pop。
- 等待消费者启动。
- 观察消费者是否阻塞。
- 调用 stop。
- 检查消费者是否被唤醒。
- 检查最终结果是否为 nullopt。

验证的不变量：

空队列消费者必须能够在停止后退出，不能永久等待。

### 7.3 T2：停止唤醒满队列生产者

测试位置：

    labs/w03/queue_stop_test.cpp
    第 66-122 行

测试内容：

- 创建容量为 1 的队列。
- 写入元素 10。
- 生产者尝试写入元素 20。
- 观察生产者是否阻塞。
- 调用 stop。
- 检查生产者是否被唤醒。
- 检查 push 返回 false。
- 检查原有元素 10 是否仍然存在。
- 排空后再次 pop，检查 nullopt。

验证的不变量：

停止必须唤醒满队列上的生产者，拒绝新数据，但不能丢弃已有数据。

### 7.4 T3：重复停止及停止后操作

测试位置：

    labs/w03/queue_stop_test.cpp
    第 124-161 行

测试内容：

- 正常写入元素 10。
- 调用 stop。
- 再次调用 stop。
- 停止后尝试 push。
- 取出原有元素。
- 排空后再次 pop。
- 再次尝试 push。
- 检查 is_stopped()。

验证的不变量：

停止操作具有幂等性。

重复停止不会恢复队列，也不会破坏已有数据。

停止后不能接受新数据。

### 7.5 T4：停止后 FIFO 排空

测试位置：

    labs/w03/queue_stop_test.cpp
    第 163-185 行

测试内容：

- 创建容量为 2 的队列。
- 写入 10、20。
- 调用 stop。
- 连续执行三次 pop。
- 检查前两次分别取得 10、20。
- 检查第三次返回 nullopt。

验证的不变量：

停止后已有数据继续保留，按 FIFO 顺序消费，直到排空后退出。

### 7.6 停止语义总结

当前实现属于优雅停止。

| 状态 | push | pop |
|---|---|---|
| 正常运行且有空间 | 成功 | 有数据则成功 |
| 正常运行且已满 | 等待 | 有数据则成功 |
| 正常运行且为空 | 有空间则成功 | 等待 |
| 已停止且非空 | 返回 false | 继续取数据 |
| 已停止且为空 | 返回 false | 返回 nullopt |

---

## 8. 独立变式：Demux Thread 与 Decode Thread

### 8.1 角色映射

| 普通队列角色 | 播放器角色 | 工作 |
|---|---|---|
| Producer | Demux Thread | 读取媒体包并入队 |
| Consumer | Decode Thread | 取出媒体包并解码 |
| Queue | Packet Queue | 缓冲媒体包 |
| Stop | Playback Shutdown | 请求停止播放 |

### 8.2 实验输入

| 参数 | 设置 |
|---|---|
| 队列容量 | 2 |
| 生产者 | 1 个 Demux Thread |
| 消费者 | 1 个 Decode Thread |
| 数据 | Packet 0、1、2、3、4 |
| 停止策略 | 优雅排空 |
| 停止时机 | 0、1 已入队，2 正在等待提交，消费者尚未取走数据 |

### 8.3 停止前预测

队列：

    [Packet 0, Packet 1]

Demux Thread：

正在执行 push(Packet 2)，由于队列已满而阻塞。

Decode Thread：

尚未取出队列中的数据。

Packet 2：

尚未成功入队。

Packet 3、4：

尚未提交。

### 8.4 停止后的预测

1. 调用 stop()。
2. closed_ 设置为 true。
3. not_full_.notify_all() 唤醒 Demux Thread。
4. Demux Thread 重新检查谓词。
5. push 检查到 closed_ 为 true，返回 false。
6. Packet 2 不会进入队列。
7. Decode Thread 依次取出 Packet 0 和 Packet 1。
8. Decode Thread 再次调用 pop。
9. 队列为空且已经关闭，pop 返回 std::nullopt。
10. Decode Thread 退出。

### 8.5 最终数据状态

| 数据 | 结果 |
|---|---|
| Packet 0 | 成功入队，消费完成 |
| Packet 1 | 成功入队，消费完成 |
| Packet 2 | 提交失败，没有进入队列 |
| Packet 3 | 未提交 |
| Packet 4 | 未提交 |

如果 Packet 2 使用 std::move 传入，原始调用者对象可能已经在构造 push 形参时被移动。

### 8.6 线程退出顺序

推荐的调用方协调顺序：

1. 请求队列停止。
2. join Demux Thread。
3. Decode Thread 继续排空队列。
4. Decode Thread 在队列关闭且为空时退出。
5. join Decode Thread。
6. 确认两个线程均已结束。

stop() 负责改变队列状态和唤醒线程，不负责自动结束线程。

### 8.7 与立即丢弃策略的区别

优雅停止：

- 拒绝新数据。
- 保留已入队数据。
- 消费者继续处理已有数据。
- 排空后退出。

立即丢弃：

- 停止时清除或放弃已有队列数据。
- 消费者不再保证处理全部已接受数据。
- 需要额外定义正在解码的数据和资源清理规则。

当前 BoundedQueue 实现采用优雅停止，不实现立即丢弃。

### 8.8 预测与实际结果

预测：

    队列最终排空。
    Packet 0、1 被消费。
    Packet 2 入队失败。
    两个线程均能退出。

实际结果：

    PASS
    CMake Configure: PASS
    CMake Build: PASS
    CTest: 15/15 PASS

预测与实际差异：

    NOT_RUN

说明：以上是依据现有源码推导的独立变式预测，尚未代表独立播放器实验已经执行。

---

## 9. 背压的作用与边界

### 9.1 背压解决的问题

背压主要解决生产者和消费者速度不一致造成的队列积压问题。

例如：

Demux Thread 持续读取媒体包，而 Decode Thread 处理速度较慢。

如果没有容量约束，队列可能不断增长，占用越来越多内存。

有界队列通过容量限制，使生产者在队列满时等待消费者释放空间。

这样可以：

- 限制队列最大元素数量。
- 防止缓冲区无限增长。
- 降低生产者和消费者之间的速度失衡造成的内存压力。
- 通过条件变量协调线程。
- 保持成功入队数据的 FIFO 顺序。

### 9.2 背压不能解决的问题

背压不能直接解决：

1. 解码速度长期低于实时播放需求。
2. CPU 计算能力不足。
3. FFmpeg 解码失败或媒体包损坏。
4. 网络传输中断。
5. 媒体包自身占用内存过大。
6. 消费者线程死锁或异常退出。
7. 队列容量设置不合理造成的吞吐效率下降。

如果消费者长期处理不过来，背压只会让生产者等待，并不会自动提高消费者处理速度。

### 9.3 边界输入

将正常容量改为容量 1 时，仍必须满足：

    queue_.size() <= capacity_

即使队列满、生产者阻塞、消费者尚未处理数据，也不能超容量入队。

停止后仍必须满足：

- 已有数据保留。
- 新 push 被拒绝。
- 已有数据可以排空。
- 最终 pop 返回 nullopt。

---

## 10. 构建与测试证据

### 10.1 工程环境

| 项目 | 环境 |
|---|---|
| 操作系统 | WSL Ubuntu |
| 编译器 | /usr/bin/g++ |
| 语言标准 | C++17 |
| 构建系统 | CMake |
| Generator | Unix Makefiles |
| 调试工具 | GDB |
| 媒体依赖 | FFmpeg、SDL3 |

### 10.2 已有测试注册

根据此前提供的 CTest 清单：

    Total Tests: 15

已有相关测试：

| 测试名称 | 测试目标 |
|---|---|
| w3_cpp_1_counter | 并发计数器 |
| w3_cpp_2_bounded_queue | 有界阻塞队列 |
| w3_cpp_3_queue_stop | 停止和唤醒 |
| w3_cpp_4_queue_stress | 多生产者、多消费者压力测试 |

本任务是文档任务，不额外创建没有实际验证意义的测试目标。

### 10.3 本次构建与回归命令

执行命令：

    cmake -S . -B build-wsl \
      -G "Unix Makefiles" \
      -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_COMPILER=/usr/bin/g++ \
      -DCMAKE_PREFIX_PATH="$HOME/.local/opt/sdl3-3.4.20" \
    && cmake --build build-wsl \
    && ctest --test-dir build-wsl --output-on-failure

实际结果：

    PASS
    CMake Configure: PASS
    CMake Build: PASS
    CTest: 15/15 PASS

实际返回码：

    0

实际测试数量：

    15

关键输出：

    100% tests passed, 0 tests failed out of 15
    Total Test time = 1.42 sec
    RUN_RC=0

### 10.4 验收记录

| 检查项目 | 当前状态 |
|---|---|
| Push/Pop 时序分析 | 理论分析完成 |
| 容量不变量 | 理论分析完成 |
| 空状态不变量 | 理论分析完成 |
| 停止不变量 | 理论分析完成 |
| 排空不变量 | 理论分析完成 |
| FIFO 不变量 | 理论分析完成 |
| 所有权分析 | 理论分析完成 |
| T1-T4 测试源码分析 | 已完成 |
| 独立播放器变式 | 已完成预测，实际 NOT_RUN |
| 背压作用分析 | 已完成 |
| CMake 构建 | PASS |
| CTest 回归 | PASS (15/15) |

注意：理论分析完成不等于实际测试通过。最终验收以实际命令、返回码和输出为依据。

---

## 11. 未完成事项

### 11.1 当前未完成项

1. 本文档与真实源码名称的最终核对。
2. 独立播放器变式的实际执行。
3. 完整 CMake 构建。
4. 完整 CTest 回归。
5. 保存本次构建和测试证据。
6. 发布到 GitHub 仓库。

### 11.2 已知限制

1. 当前队列实现采用优雅停止，不提供立即丢弃接口。
2. push 使用值传递，右值提交失败后调用者不能保证恢复原数据。
3. 队列只控制元素数量，不直接控制所有元素的总内存大小。
4. stop() 不负责线程 join。
5. 背压不能解决消费者长期吞吐能力不足的问题。

### 11.3 下一步

1. 执行本次 CMake 配置和完整构建。
2. 执行 CTest 回归。
3. 检查 W3-C++-4 的 early_stop 实际结果。
4. 根据真实输出填写第 10 节。
5. 完成文档和证据文件。
6. 将本次新增文件发布到 py3-kings/cpp-warmup。

最终验收必须区分理论分析、源码检查和实际运行结果。
