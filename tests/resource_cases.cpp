#include <cstdio>
#include <memory>
#include <stdexcept>
#include <utility>

// TODO 1: 实现可注入的关闭计数器
struct CountingCloser {
    int* close_count;


void operator()(std::FILE* file) const noexcept {
    // TODO 1.1: 空指针不能关闭
    if (file == nullptr) {
        return;
    }
    const int result = std::fclose(file);

if (close_count != nullptr) {
    ++(*close_count);
}
}

};

using FileOwner =
    std::unique_ptr<std::FILE, CountingCloser>;

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// TODO 2: 正常打开并析构

bool test_normal_close() {
    int close_count = 0;

    {
        // 创建本次实验专用文件
        std::FILE* raw = std::fopen(
            "artifacts/w2-cpp-4-normal.txt",
            "w"
        );

        require(raw != nullptr, "normal fopen failed");

        // 将资源交给 unique_ptr
        FileOwner owner(
            raw,
            CountingCloser{&close_count}
        );

        require(owner.get() != nullptr, "owner is empty");
    }

    // 离开作用域后，unique_ptr 应自动关闭资源
    const bool passed = close_count == 1;

    std::printf(
        "[NORMAL CLOSE] close_count=%d expected=1\n",
        close_count
    );

    require(passed, "normal close count must equal 1");

    std::printf("[NORMAL CLOSE] PASS\n");

    return true;
}


// TODO 3: 打开后抛异常

bool test_exception_close() {
    int close_count = 0;
    bool exception_caught = false;

    try {
        // TODO 3.1：成功打开文件
        std::FILE* raw = std::fopen(
            "artifacts/w2-cpp-4-exception.txt",
            "w"
        );

        require(raw != nullptr, "exception fopen failed");

        // TODO 3.2：将资源交给 unique_ptr
        FileOwner owner(
            raw,
            CountingCloser{&close_count}
        );

        require(owner.get() != nullptr, "exception owner is empty");

        // TODO 3.3：资源已经获得，现在主动制造异常
        throw std::runtime_error(
            "intentional exception after opening"
        );
    }
    catch (const std::runtime_error& error) {
        exception_caught = true;

        std::printf(
            "[EXCEPTION] caught=%s\n",
            error.what()
        );
    }

    // TODO 3.4：验证异常捕获和资源释放
    const bool passed =
        exception_caught &&
        close_count == 1;

    std::printf(
        "[EXCEPTION CLOSE] caught=%s close_count=%d expected=1\n",
        exception_caught ? "yes" : "no",
        close_count
    );

    require(passed, "exception path resource close failed");

    std::printf("[EXCEPTION CLOSE] PASS\n");

    return true;
}


// TODO 4: 打开失败

bool test_open_failure() {
    int close_count = 0;
    bool owner_empty = false;

    {
        std::FILE* raw = std::fopen(
            "artifacts/w2-cpp-4-missing-dir/file.txt",
            "w"
        );

        // 即使意外打开成功，也先交给 owner 管理，
        // 避免测试失败时泄漏资源。
        FileOwner owner(
            raw,
            CountingCloser{&close_count}
        );

        owner_empty = owner.get() == nullptr;
    }

    // owner 已经析构，现在检查实际关闭次数。
    const bool passed =
        owner_empty &&
        close_count == 0;

    std::printf(
        "[OPEN FAILURE] owner_empty=%s close_count=%d expected=0\n",
        owner_empty ? "yes" : "no",
        close_count
    );

    require(passed, "open failure resource invariant violated");

    std::printf("[OPEN FAILURE] PASS\n");

    return true;
}


// TODO 5: 空对象析构

bool test_empty_destructor() {
    int close_count = 0;
    bool owner_empty = false;

    {
        // 创建不拥有任何资源的 unique_ptr
        FileOwner owner(
            nullptr,
            CountingCloser{&close_count}
        );

        owner_empty = owner.get() == nullptr;
    }

    // owner 已析构，检查是否发生错误释放
    const bool passed =
        owner_empty &&
        close_count == 0;

    std::printf(
        "[EMPTY DESTRUCTOR] owner_empty=%s "
        "close_count=%d expected=0\n",
        owner_empty ? "yes" : "no",
        close_count
    );

    require(
        passed,
        "empty owner must not close a resource"
    );

    std::printf("[EMPTY DESTRUCTOR] PASS\n");

    return true;
}


// TODO 6: 移动赋值
bool test_move_assignment() {
    int target_close_count = 0;
    int source_close_count = 0;

    bool source_empty = false;
    bool target_received = false;
    bool old_resource_released = false;
    int target_count_after_assignment = -1;
    int source_count_after_assignment = -1;
    int target_count_after_destruction = -1;
int source_count_after_destruction = -1;


    {
        // TODO 6.1：打开目标文件 A
	std::FILE* target_raw = std::fopen(
    "artifacts/w2-cpp-4-move-target.txt",
    "w"
);

        // TODO 6.2：创建 target，
        // 使用 target_close_count
	require(target_raw != nullptr, "open target resource A failed");

FileOwner target(
    target_raw,
    CountingCloser{&target_close_count}
);

        // TODO 6.3：打开源文件 B
	std::FILE* source_raw = std::fopen(
    "artifacts/w2-cpp-4-move-source.txt",
    "w"
);

        // TODO 6.4：创建 source，
        // 使用 source_close_count
	
require(source_raw != nullptr, "open source resource B failed");

FileOwner source(
    source_raw,
    CountingCloser{&source_close_count}
);
        // TODO 6.5：保存 source 原来的
        // TODO 6.6：执行移动赋值
	std::FILE* source_resource = source.get();
	target = std::move(source);

        // TODO 6.7：检查 source 是否为空
	source_empty = source.get() == nullptr;

        // TODO 6.8：检查 target 是否接管 B
	target_received =
    target.get() == source_resource;
        // TODO 6.9：检查 A 是否已经释放
	old_resource_released =
    target_close_count == 1 &&
    source_close_count == 0;
	// 保存移动赋值之后的计数快照
	target_count_after_assignment = target_close_count;
        source_count_after_assignment = source_close_count;

    }
    target_count_after_destruction = target_close_count;
source_count_after_destruction = source_close_count;
    const bool passed =
        source_empty &&
        target_received &&
        old_resource_released &&
        target_count_after_assignment == 1 &&
        source_count_after_assignment == 0 &&
target_count_after_destruction == 1 &&
source_count_after_destruction == 1;

std::printf(
    "[MOVE ASSIGNMENT FINAL] "
    "target_close_count=%d expected=1 "
    "source_close_count=%d expected=1\n",
    target_count_after_destruction,
    source_count_after_destruction
);

    std::printf(
        "[MOVE ASSIGNMENT STATE] source_empty=%s "
        "target_received=%s old_resource_released=%s\n",
        source_empty ? "yes" : "no",
        target_received ? "yes" : "no",
        old_resource_released ? "yes" : "no"
    );

    std::printf(
        "[MOVE ASSIGNMENT STATE] "
        "target_close_after_assign=%d "
        "source_close_after_assign=%d\n",
        target_count_after_assignment,
        source_count_after_assignment
    );

    require(passed, "move assignment state check failed");

    std::printf("[MOVE ASSIGNMENT STATE] PASS\n");

    return true;
}


int main() {
    try {
        test_normal_close();
	test_exception_close();
	require(test_open_failure(),"open failure test returned false");
	require(
    test_empty_destructor(),
    "empty destructor test failed"
);
    require(
    test_move_assignment(),
    "move assignment test failed"
);
    std::printf("=== W2-C++-4 STEP 6: PASS ===\n");
        return 0;
    }
    catch (const std::exception& error) {
        std::fprintf(
            stderr,
            "[TEST FAILED] %s\n",
            error.what()
        );

        return 1;
    }
}

