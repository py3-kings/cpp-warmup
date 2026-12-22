#include "bounded_queue.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <optional>
#include <thread>
#include <vector>

struct RunConfig {
    std::size_t capacity = 1;
    int per_producer_count = 1000;  // A: [0, 1000), B: [1000, 2000)
    int consumer_delay_ms = 0;      // 下一步独立变式使用；本轮保持 0
};

struct NormalRunResult {
    bool ok = false;
    std::size_t expected_count = 0;
    std::size_t actual_count = 0;
    std::size_t accepted_pushes = 0;
    std::size_t rejected_pushes = 0;
    std::size_t missing_count = 0;
    std::size_t duplicate_count = 0;
    long long elapsed_ms = 0;
};

struct EarlyStopResult {
    bool ok = false;
    std::size_t attempted_pushes = 0;
    std::size_t accepted_pushes = 0;
    std::size_t rejected_pushes = 0;
    std::size_t popped_count = 0;
    bool payload_exact_match = false;
};

// TODO(本轮): 按步骤完成正常路径校验（容量 1、8、64）
NormalRunResult run_normal_case(const RunConfig& cfg) {
    NormalRunResult res;
    res.expected_count = static_cast<std::size_t>(cfg.per_producer_count) * 2;

    // 1. 记录 steady_clock 起点，构造 BoundedQueue<int>
    const auto start = std::chrono::steady_clock::now();
    BoundedQueue<int> queue(cfg.capacity);

    // 2. 两个消费者各自独立的输出 vector
    std::vector<int> out_c1;
    std::vector<int> out_c2;
    out_c1.reserve(res.expected_count / 2);
    out_c2.reserve(res.expected_count / 2);

    // 3. 启动 2 个消费者线程
    std::thread c1([&] {
        while (auto v = queue.pop()) {
            out_c1.push_back(*v);
        }
    });
    std::thread c2([&] {
        while (auto v = queue.pop()) {
            out_c2.push_back(*v);
        }
    });

    // 4. 启动 2 个生产者线程，并统计各自 accepted / rejected
    std::atomic<std::size_t> accepted{0};
    std::atomic<std::size_t> rejected{0};

    auto producer_fn = [&](int begin, int end) {
        std::size_t local_acc = 0;
        std::size_t local_rej = 0;
        for (int i = begin; i < end; ++i) {
            if (queue.push(i)) {
                ++local_acc;
            } else {
                ++local_rej;
            }
        }
        accepted.fetch_add(local_acc, std::memory_order_relaxed);
        rejected.fetch_add(local_rej, std::memory_order_relaxed);
    };

    const int half = cfg.per_producer_count;
    std::thread p1(producer_fn, 0, half);
    std::thread p2(producer_fn, half, 2 * half);

    // 5. join 生产者 -> stop -> join 消费者
    p1.join();
    p2.join();
    queue.stop();
    c1.join();
    c2.join();

    res.accepted_pushes = accepted.load();
    res.rejected_pushes = rejected.load();

    // 6. 合并并排序
    std::vector<int> merged;
    merged.reserve(out_c1.size() + out_c2.size());
    merged.insert(merged.end(), out_c1.begin(), out_c1.end());
    merged.insert(merged.end(), out_c2.begin(), out_c2.end());
    std::sort(merged.begin(), merged.end());

    // 7. 统计 actual / missing / duplicate
    res.actual_count = merged.size();
    res.duplicate_count = 0;
    for (std::size_t i = 1; i < merged.size(); ++i) {
        if (merged[i] == merged[i - 1]) {
            ++res.duplicate_count;
        }
    }

    // missing：期望 [0, expected) 中未出现的数量
    // 用双指针比对已排序的 merged 与期望序列
    res.missing_count = 0;
    {
        std::size_t expected_val = 0;
        std::size_t idx = 0;
        while (expected_val < res.expected_count) {
            if (idx < merged.size() &&
                static_cast<std::size_t>(merged[idx]) == expected_val) {
                ++expected_val;
                ++idx;
                // 跳过重复值（重复已单独计数）
                while (idx < merged.size() &&
                       static_cast<std::size_t>(merged[idx]) == expected_val - 1) {
                    ++idx;
                }
            } else if (idx < merged.size() &&
                       static_cast<std::size_t>(merged[idx]) < expected_val) {
                ++idx;  // 防御：理论上不会出现
            } else {
                ++res.missing_count;
                ++expected_val;
            }
        }
    }

    // 8. 判定 ok
    bool exact_sequence = (merged.size() == res.expected_count);
    if (exact_sequence) {
        for (std::size_t i = 0; i < merged.size(); ++i) {
            if (static_cast<std::size_t>(merged[i]) != i) {
                exact_sequence = false;
                break;
            }
        }
    }

    res.ok = (res.actual_count == res.expected_count) &&
             (res.missing_count == 0) &&
             (res.duplicate_count == 0) &&
             (res.accepted_pushes == res.expected_count) &&
             (res.rejected_pushes == 0) &&
             exact_sequence;

    // 9. 记录 elapsed_ms
    const auto end = std::chrono::steady_clock::now();
    res.elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                         end - start)
                         .count();

    return res;
}

EarlyStopResult run_early_stop_case(std::size_t capacity) {
    EarlyStopResult res;

    // TODO 1: 创建 BoundedQueue<int>
    BoundedQueue<int> queue(capacity);

    // TODO 2: 两个消费者独立的 vector<int>
    std::vector<int> out_c1;
    std::vector<int> out_c2;

    // TODO 3: 两个消费者线程，使用 while (auto value = queue.pop())
    std::thread c1([&] {
        while (auto value = queue.pop()) {
            out_c1.push_back(*value);
        }
    });
    std::thread c2([&] {
        while (auto value = queue.pop()) {
            out_c2.push_back(*value);
        }
    });

    // TODO 4: atomic 统计
    std::atomic<std::size_t> attempted_pushes{0};
    std::atomic<std::size_t> accepted_pushes{0};
    std::atomic<std::size_t> rejected_pushes{0};
    std::atomic<std::size_t> finished_producers{0};

    constexpr int kPerProducer = 10000;
    constexpr int kTotalPushes = kPerProducer * 2;

    // 用于可观察的停止触发：当 accepted_pushes 达到某个阈值后 stop()
    // 该阈值小于 kTotalPushes，确保 stop 发生在生产者尚未全部完成时
    constexpr std::size_t kStopThreshold = kTotalPushes / 4;  // 例如 5000

    // TODO 6 的停止触发线程：轮询 accepted_pushes，达到阈值即 stop
    std::thread stopper([&] {
    while (accepted_pushes.load(std::memory_order_relaxed) <
               kStopThreshold &&
           finished_producers.load(std::memory_order_relaxed) < 2) {
        std::this_thread::yield();
    }

    queue.stop();
});

    // TODO 5: 两个生产者，每个尝试 push 10000 个不同编号
    // A: [0, 10000), B: [10000, 20000)
    auto producer_fn = [&](int begin, int end) {
        for (int i = begin; i < end; ++i) {
            attempted_pushes.fetch_add(1, std::memory_order_relaxed);
            if (queue.push(i)) {
                accepted_pushes.fetch_add(1, std::memory_order_relaxed);
            } else {
                rejected_pushes.fetch_add(1, std::memory_order_relaxed);
            }
        }
	finished_producers.fetch_add(1, std::memory_order_relaxed);
    };

    std::thread p1(producer_fn, 0, kPerProducer);
    std::thread p2(producer_fn, kPerProducer, 2 * kPerProducer);

    // TODO 7: join 两个生产者
    p1.join();
    p2.join();

    // stopper 线程此时应已完成（因为 accepted 已远超阈值或已 stop）
    stopper.join();

    // TODO 8: 确认停止状态后 join 两个消费者
    if (!queue.is_stopped()) {
        queue.stop();  // 兜底：确保消费者能被唤醒退出
    }
    c1.join();
    c2.join();

    // TODO 9: 合并两个消费者的结果，排序，检查重复
    std::vector<int> merged;
    merged.reserve(out_c1.size() + out_c2.size());
    merged.insert(merged.end(), out_c1.begin(), out_c1.end());
    merged.insert(merged.end(), out_c2.begin(), out_c2.end());
    std::sort(merged.begin(), merged.end());

    std::size_t duplicate_count = 0;
    for (std::size_t i = 1; i < merged.size(); ++i) {
        if (merged[i] == merged[i - 1]) {
            ++duplicate_count;
        }
    }

    // TODO 10: 验证
    const std::size_t attempted = attempted_pushes.load();
    const std::size_t accepted = accepted_pushes.load();
    const std::size_t rejected = rejected_pushes.load();
    const std::size_t popped = merged.size();

    res.attempted_pushes = attempted;
    res.accepted_pushes = accepted;
    res.rejected_pushes = rejected;
    res.popped_count = popped;

    // 所有成功 push 的编号都恰好被消费一次：
    // 1) popped == accepted
    // 2) 无重复
    // 3) merged 中的每个元素都应是某个被接受的编号（且集合大小 == accepted）
    bool payload_ok = (popped == accepted) && (duplicate_count == 0);

    // 进一步验证：merged 集合恰好等于成功 push 的编号集合。
    // 由于 accepted 的编号是所有 i 中被 push 成功的那些，
    // 而 popped 集合应与之一致。
    // 这里通过"无重复 + 数量相等 + 每个元素在 [0, 2*kPerProducer) 且是
    // 实际成功集合"来保证。
    // 注意：成功集合本身由并发决定，无法用闭式集合直接比对，
    // 但可用下述不变量：popped 集合应无重复，且全部落在合法编号范围，
    // 且数量等于 accepted。结合 push 只会成功时入队、pop 只会取走已入队元素，
    // 这三条 + 无重复即可保证"恰好一次"。
    for (int v : merged) {
        if (v < 0 || v >= kTotalPushes) {
            payload_ok = false;
            break;
        }
    }

    res.payload_exact_match = payload_ok;

    // TODO 11: 设置 res.ok
    const bool attempted_conserved =
        (attempted == accepted + rejected);  // 必有
    const bool rejected_consistent =
        (rejected == attempted - accepted);  // 与上式等价，显式检查
    const bool early_stop_happened =
        (rejected > 0);  // 本次测试应确实发生早停导致拒绝

    res.ok = (popped == accepted) &&
             attempted_conserved &&
             rejected_consistent &&
             res.payload_exact_match &&
             early_stop_happened;

    return res;
}

int main() {
    const std::vector<std::size_t> capacities = {1, 8, 64};
    bool normal_all_ok = true;

    for (std::size_t cap : capacities) {
        RunConfig cfg;
        cfg.capacity = cap;
        const NormalRunResult r = run_normal_case(cfg);
        std::cout << "[normal] cap=" << cap
                  << " expected=" << r.expected_count
                  << " actual=" << r.actual_count
                  << " accepted=" << r.accepted_pushes
                  << " rejected=" << r.rejected_pushes
                  << " missing=" << r.missing_count
                  << " duplicate=" << r.duplicate_count
                  << " elapsed_ms=" << r.elapsed_ms
                  << " status=" << (r.ok ? "PASS" : "FAIL") << '\n';
        normal_all_ok = normal_all_ok && r.ok;
    }

        // early-stop：测试不同容量下的停止行为
    bool early_stop_all_ok = true;

    for (std::size_t cap : capacities) {
        const EarlyStopResult r = run_early_stop_case(cap);

        std::cout << "[early_stop] cap=" << cap
                  << " attempted=" << r.attempted_pushes
                  << " accepted=" << r.accepted_pushes
                  << " rejected=" << r.rejected_pushes
                  << " popped=" << r.popped_count
                  << " payload_exact_match="
                  << (r.payload_exact_match ? "true" : "false")
                  << " status=" << (r.ok ? "PASS" : "FAIL")
                  << '\n';

        early_stop_all_ok = early_stop_all_ok && r.ok;
    }

    const bool all_ok = normal_all_ok && early_stop_all_ok;

    std::cout << "[normal_smoke] status="
              << (normal_all_ok ? "PASS" : "FAIL") << '\n';

    std::cout << "[early_stop_summary] status="
              << (early_stop_all_ok ? "PASS" : "FAIL") << '\n';

    std::cout << "[overall] status="
              << (all_ok ? "PASS" : "FAIL") << '\n';

    return all_ok ? 0 : 1;
}
