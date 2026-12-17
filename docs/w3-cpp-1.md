# W3-C++-1：观察锁与线程

## 1. 实验目标

使用两个线程观察共享计数器的数据竞争，
通过 std::mutex 和 std::lock_guard 修复竞态。

为后续支持停止和背压的有界队列建立线程同步基础。

## 2. 实验环境

- 操作系统：WSL Ubuntu
- 编译器：G++ 13.3.0
- C++ 标准：C++17
- CMake：3.28.3
- GDB：15.1
- 构建生成器：Unix Makefiles
- 线程依赖：Threads::Threads

## 3. 文件与接口

主要源文件：

- labs/w03/counter.cpp
- CMakeLists.txt

实验函数：

- run_unlocked_experiment()
- run_locked_experiment()
- run_independent_counter_variant()

正式入口：

- main()

## 4. 资源归属

| 资源 | 所有权与访问方式 |
|---|---|
| counter | main 所属实验函数的局部变量，两个工作线程共享 |
| counter_mutex | 实验函数局部对象，两个线程使用同一把锁 |
| lock_guard | 工作线程循环体内的局部 RAII 对象 |
| counter_a | 线程 a 独立修改 |
| counter_b | 线程 b 独立修改 |
| thread a/b | main 所属实验函数管理，使用 join 回收 |

## 5. 无锁版本

两个线程共享同一个非原子 int。

递增操作：

    ++counter;

没有互斥保护，因此两个线程之间存在数据竞争。

C++ 数据竞争属于未定义行为。

无锁函数完成了代码实现和编译检查，但没有作为正式运行验收入口调用。

不能根据无锁版本偶然输出的数字判断线程安全。

## 6. 有锁版本

使用同一个 std::mutex 保护共享计数器。

临界区：

    std::lock_guard<std::mutex> lock(counter_mutex);
    ++counter;

锁位于循环内部。

每次递增都需要取得锁，离开当前作用域后由 lock_guard 自动释放。

两个线程分别执行 join()，主线程等待线程结束后读取最终计数。

## 7. 独立计数器变式

线程 a 只修改 counter_a。

线程 b 只修改 counter_b。

两个线程不修改同一个计数器，因此不需要共享 mutex。

两个线程结束后再读取结果。

## 8. 输入与预期

每个线程递增次数：

    kIncrementsPerThread = 10000

预期：

    counter_a = 10000
    counter_b = 10000
    总数 = 20000

有锁版本的最终计数必须等于两个线程实际递增次数之和。

## 9. 实际执行结果

### 有锁版本

此前连续运行十次：

- 每次输出 20000。
- 每次返回码 0。
- 10/10 PASS。

### 独立计数器变式

最终实际输出：

    counter_a: 10000
    counter_b: 10000
    independent total: 20000

### 最终 main 验收

    actual total: 20000
    independent total: 20000

实际返回码：

    RUN_RC=0

### CMake

配置：

    CONFIG_RC=0

W3 目标编译：

    BUILD_RC=0

构建生成器：

    Unix Makefiles

### CTest 重复运行

    ctest --test-dir build-w3 \
        -R '^w3_cpp_1_counter$' \
        --output-on-failure \
        --repeat until-fail:10

实际结果：

    10/10 PASS
    CTEST_RC=0

### 全工程回归

全工程构建：

    BUILD_ALL_RC=0

全工程 CTest：

    12/12 PASS
    FULL_CTEST_RC=0

### 最终修改后的验收

最终直接运行：

    RUN_RC=0

最终 CTest：

    1/1 PASS
    CTEST_RC=0

## 10. 线程生命周期审查

未 join 的设计审查结论：

- std::thread 对象析构时仍然 joinable，会调用 std::terminate()。
- join 保证工作线程结束后主线程继续执行。
- detach 不保证局部共享资源的生命周期。
- 工作线程不能在 counter 和 mutex 销毁后继续访问它们。

本实验选择 join。

未实际执行故意遗漏 join 的错误程序。

## 11. 临界区分析

锁内：

    ++counter;

锁外：

- 循环控制；
- 下一轮循环准备。

两个线程的共享计数器递增被串行化。

每次递增均存在获取和释放锁的开销。

后续队列设计需要在保证共享不变量的前提下缩小临界区。

## 12. 边界与失败路径

已完成设计审查：

- N=0 时，两个线程不递增，最终总数应为 0。
- 大数输入必须考虑 int 的表示范围。
- 不能将有符号整数溢出当成正常计数结果。
- 线程必须在读取共享结果前完成 join。
- 无锁版本不能以偶然正确的输出作为通过依据。

注意：

0 和大数没有进行独立的实际运行测试。

本次使用固定值 10000。

## 13. 理解检查

问题一：为什么无锁版本不能简单归因于少加了几次？

回答：

少加几次只是数据竞争常见的表象之一，根本原因是未定义行为。
偶然正确不构成正确性证明。

问题二：边界输入必须维持什么不变量？

回答：

每个线程恰好递增 N 次，最终总数必须为 2N。
该性质与 N 的具体取值无关，但必须保证计数类型能够表示结果。

## 14. 已知限制

- 无锁版本只做代码审查和编译，不执行。
- 未执行 ThreadSanitizer 检测。
- 未实际运行 N=0 和大数边界。
- 未实现生产级线程队列。
- 本任务仅验证基础互斥和线程生命周期。

## 15. 最终验收

- [x] 无锁版本实现
- [x] 有锁版本实现
- [x] mutex 保护共享状态
- [x] lock_guard 管理临界区
- [x] 两线程正常 join
- [x] 有锁版本十次运行
- [x] 独立计数器变式
- [x] 独立变式运行
- [x] 生命周期设计审查
- [x] 理解检查
- [x] CMake 线程依赖
- [x] CTest 重复十次
- [x] 全工程构建
- [x] 全工程 CTest 12/12
- [x] 最终 main 返回值检查
- [ ] 0 和大数实际边界测试
- [x] GitHub 发布（本次提交）

工程核心验收：PASS

文档和证据归档：本文件及 evidence 目录记录。

GitHub 交付：待完成。
