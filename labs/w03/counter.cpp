#include <iostream>
#include <mutex>
#include <thread>

namespace {

constexpr int kIncrementsPerThread = 10000;
constexpr int kExpectedTotal = 2 * kIncrementsPerThread;

// TODO 1:
// 两个线程共享 counter。
// 不使用互斥锁。
// 该函数存在数据竞争，不应作为正常验收程序执行。
int run_unlocked_experiment() {
    int counter = 0;

    auto work = [&counter]() {
        for (int i = 0; i < kIncrementsPerThread; ++i) {
            // TODO: 无锁递增 counter
++counter;
        }
    };

    // TODO: 创建两个线程
std::thread a(work);
std::thread b(work);
    // TODO: 等待两个线程结束
a.join();
b.join();

    return counter;
}

// TODO 2:
// 两个线程共享 counter。
// 使用同一把 mutex 保护共享状态。
int run_locked_experiment() {
    int counter = 0;
    std::mutex counter_mutex;

    auto work = [&counter, &counter_mutex]() {
        for (int i = 0; i < kIncrementsPerThread; ++i) {

            // TODO: 使用 lock_guard 获取 counter_mutex
	    std::lock_guard<std::mutex> lock(counter_mutex);
            // TODO: 在临界区递增 counter
    	++counter;

        }
    };

    // TODO: 创建两个线程
std::thread a(work);
    // TODO: 分别 join
std::thread b(work);
a.join();
b.join();
    // TODO: 返回最终 counter

    return counter;
}

// TODO 3:
// 两个线程分别操作独立计数器。
int run_independent_counter_variant() {
    int counter_a = 0;
    int counter_b = 0;

    auto work_a = [&counter_a]() {
        for (int i = 0; i < kIncrementsPerThread; ++i) {
            // TODO: 只修改 counter_a
++counter_a;
        }
    };

    auto work_b = [&counter_b]() {
        for (int i = 0; i < kIncrementsPerThread; ++i) {
            // TODO: 只修改 counter_
++counter_b;
        }
    };

    // TODO: 创建两个线程
    // TODO: join 两个线程
std::thread a(work_a);
std::thread b(work_b);
a.join();
b.join();
std::cout << "counter_a: " << counter_a << '\n';
std::cout << "counter_b: " << counter_b << '\n';
    return counter_a + counter_b;
}

} // namespace

int main() {
    // 正式验收：有锁版本
    const int actual_total = run_locked_experiment();

    // 独立变式：两个线程分别操作不同计数器
    const int independent_total = run_independent_counter_variant();

    std::cout << "actual total: " << actual_total << '\n';
    std::cout << "independent total: " << independent_total << '\n';

    // 两种实验均满足预期才返回成功
    return (actual_total == kExpectedTotal &&
            independent_total == kExpectedTotal) ? 0 : 1;
}
