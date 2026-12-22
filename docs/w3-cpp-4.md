# W3-C++-4：测试多生产者、多消费者

## 1. 任务目标

验证有界阻塞队列在多生产者、多消费者并发场景下的正确性，以及 stop() 提前停止行为。

## 2. 实现文件

- labs/w03/queue_stress.cpp
- include/bounded_queue.hpp
- CMakeLists.txt

## 3. 实现内容

1. 两个生产者，每个尝试 push 10000 个不同编号。
2. 两个独立消费者线程。
3. 使用 atomic 统计 attempted、accepted、rejected。
4. 使用 stopper 线程监控成功入队数量。
5. 达到停止阈值后调用 queue.stop()。
6. 使用 finished_producers 防止 stopper 无限等待。
7. join 所有生产者、停止线程和消费者。
8. 合并消费者结果并排序。
9. 检查重复编号、合法编号范围和消费数量。
10. 检查生产统计守恒关系。

## 4. 正常路径结果

| 容量 | Expected | Actual | 结果 |
|---:|---:|---:|---|
| 1 | 2000 | 2000 | PASS |
| 8 | 2000 | 2000 | PASS |
| 64 | 2000 | 2000 | PASS |

## 5. Early Stop 实际结果

| 容量 | Attempted | Accepted | Rejected | Popped | 结果 |
|---:|---:|---:|---:|---:|---|
| 1 | 20000 | 5000 | 15000 | 5000 | PASS |
| 8 | 20000 | 5001 | 14999 | 5001 | PASS |
| 64 | 20000 | 5093 | 14907 | 5093 | PASS |

所有容量均满足：

- attempted = accepted + rejected
- accepted = popped
- rejected > 0
- 无重复消费
- payload_exact_match = true

## 6. 构建和测试环境

- WSL Ubuntu
- Linux G++
- C++17
- CMake
- Unix Makefiles
- Build directory: build-wsl

## 7. 实际执行命令

```bash
cmake -S . -B build-wsl
cmake --build build-wsl -j2
timeout 15s ./build-wsl/artifacts/w3_queue_stress
ctest --test-dir build-wsl --output-on-failure



