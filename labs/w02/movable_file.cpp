#include <cerrno>
#include <cstdio>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

// W2-C++-3: movable file resource wrapper

class FileGuard {
private:
    std::FILE* file_ = nullptr;

    inline static int close_count_ = 0;
    inline static int close_fail_count_ = 0;
    inline static int move_construct_count_ = 0;

public:
    // 复用 W1 构造函数
    explicit FileGuard(const char* path) {
        file_ = std::fopen(path, "w");

        if (file_ == nullptr) {
            const int error = errno;

            throw std::system_error(
                error,
                std::generic_category(),
                std::string("fopen failed: ") + path
            );
        }

        std::printf("[OPEN] %s\n", path);
    }

    // 复用 W1 析构函数
    ~FileGuard() noexcept {
        if (file_ != nullptr) {
            const int result = std::fclose(file_);
            file_ = nullptr;

            ++close_count_;

            if (result != 0) {
                ++close_fail_count_;
            }

            std::printf(
                "[CLOSE] count=%d status=%s\n",
                close_count_,
                result == 0 ? "ok" : "failed"
            );
        }
    }

    // 禁止复制
    FileGuard(const FileGuard&) = delete;
    FileGuard& operator=(const FileGuard&) = delete;

    // 移动构造
    FileGuard(FileGuard&& other) noexcept
        : file_(nullptr) {

        // TODO 1: 接管 other.file_
        ++move_construct_count_;
        file_ = std::exchange(other.file_, nullptr);
        // TODO 2: 将 other.file_ 设置为空
    }

    // 移动赋值
    FileGuard& operator=(FileGuard&& other) noexcept {

        // TODO 3: 判断是否自移动
        // TODO 4: 释放目标已有资源
        // TODO 5: 接管源对象资源
        // TODO 6: 清空源对象
	if (this != &other){
	    if (file_!=nullptr){
	        const int result = std::fclose(file_);
	        file_ = nullptr;
	        ++close_count_;
	        if(result != 0){
		    ++close_fail_count_;
	        }
	        std::printf("[CLOSE] count=%d status=%s\n",close_count_,result == 0 ? "ok":"failed");
	    }
	    file_ = std::exchange(other.file_,nullptr);
	}
        return *this;
    }

    std::FILE* get() const noexcept {
        return file_;
    }

    // 只读查询：检查是否持有有效文件资源
    bool is_open() const noexcept{
	return file_ != nullptr;
    }

    static int close_count() noexcept {
        return close_count_;
    }

    static int close_fail_count() noexcept {
        return close_fail_count_;
    }

    static int move_construct_count() noexcept {
        return move_construct_count_;
    }
};

// 编译期接口检查
static_assert(
    !std::is_copy_constructible_v<FileGuard>,
    "FileGuard must not be copy constructible"
);

static_assert(
    !std::is_copy_assignable_v<FileGuard>,
    "FileGuard must not be copy assignable"
);

static_assert(
    std::is_nothrow_move_constructible_v<FileGuard>,
    "Move constructor must be noexcept"
);

static_assert(
    std::is_nothrow_move_assignable_v<FileGuard>,
    "Move assignment must be noexcept"
);

// is_open 必须返回 bool
static_assert(
    std::is_same_v<
        decltype(std::declval<const FileGuard&>().is_open()),
        bool
    >,
    "is_open must return bool"
);

// is_open 必须 noexcept
static_assert(
    noexcept(std::declval<const FileGuard&>().is_open()),
    "is_open must be noexcept"
);


bool test_move_constructor() {
    const int before = FileGuard::close_count();
    const int before_fail = FileGuard::close_fail_count();

    bool source_empty = false;
    bool target_valid = false;
    bool write_ok = false;
bool before_move_open = false;
bool source_query_ok = false;
bool target_query_ok = false;
bool query_no_close = false;

{
    FileGuard source("artifacts/w2-cpp-3-move-ctor.txt");
    before_move_open = source.is_open();

    // TODO 1: 移动构造 target
    FileGuard target(std::move(source));
const int before_query = FileGuard::close_count();

source_query_ok = !source.is_open();

target_query_ok = target.is_open();

query_no_close =
    FileGuard::close_count() == before_query;

    // TODO 2: 源对象必须为空
    source_empty = (source.get() == nullptr);

    // TODO 3: 目标对象必须有效
    target_valid = (target.get() != nullptr);

    // TODO 4: 使用目标对象写入
    write_ok = std::fputs(
        "move constructor test\n",
        target.get()
    ) >= 0;

        // TODO 1: 使用 std::move 构造 target

        // TODO 2: 检查 source.get() 是否为空

        // TODO 3: 检查 target.get() 是否有效

        // TODO 4: 使用 target.get() 写入文件
    }

    // TODO 5: 验证资源只关闭一次

    // TODO 6: 验证关闭没有失败

    const bool passed =
	before_move_open &&
	source_query_ok &&
	target_query_ok &&
	query_no_close &&
        source_empty &&
        target_valid &&
        write_ok &&
        FileGuard::close_count() == before + 1 &&
        FileGuard::close_fail_count() == before_fail;

    std::printf(
        "[MOVE CONSTRUCTOR] %s\n",
        passed ? "PASS" : "FAIL"
    );
std::printf(
    "[IS_OPEN] before_move=%d source_empty=%d "
    "target_open=%d query_no_close=%d\n",
    before_move_open,
    source_query_ok,
    target_query_ok,
    query_no_close
);

    return passed;
}


bool test_move_assignment() {
    const int before = FileGuard::close_count();
    const int before_fail = FileGuard::close_fail_count();

    bool source_empty = false;
    bool target_valid = false;
    bool received_source_resource = false;
    bool write_ok = false;
    bool old_resource_released = false;

    {
        FileGuard target(
            "artifacts/w2-cpp-3-target-old.txt"
        );

        FileGuard source(
            "artifacts/w2-cpp-3-source.txt"
        );

        // TODO 1:
        // 保存 source 原来的 FILE*，用于检查所有权转移。
	std::FILE* source_resource = source.get();
        // TODO 2:
        // 执行移动赋值。
	target = std::move(source);
        // TODO 3:
        // 检查 source 是否为空。
	source_empty = (source.get() == nullptr);
        // TODO 4:
        // 检查 target 是否有效。
	target_valid = (target.get() != nullptr);
        // TODO 5:
        // 检查 target 是否接管 source 原来的 FILE*。
	received_source_resource = target.get() == source_resource;
        // TODO 6:
        // 检查 target 原有资源是否已经关闭。
        // 此时 close_count 应该增加 1。
	old_resource_released = FileGuard::close_count() == before + 1;
        // TODO 7:
        // 使用 target.get() 写入内容。
	write_ok = std::fputs("move assignment test\n",target.get()) >= 0;
    }

    // TODO 8:
    // 检查最终关闭次数是否增加 2。
    const bool close_count_ok = FileGuard::close_count() == before + 2;
    const bool close_status_ok = FileGuard:: close_fail_count() == before_fail;
    // TODO 9:
    // 检查关闭失败次数没有增加。

    const bool passed =
        source_empty &&
        target_valid &&
        received_source_resource &&
        write_ok &&
        old_resource_released &&
        close_count_ok &&
        close_status_ok;

    std::printf(
        "[MOVE ASSIGNMENT] source_empty=%s "
        "target_valid=%s resource_transferred=%s "
        "old_resource_released=%s write=%s\n",
        source_empty ? "yes" : "no",
        target_valid ? "yes" : "no",
        received_source_resource ? "yes" : "no",
        old_resource_released ? "yes" : "no",
        write_ok ? "yes" : "no"
    );

    std::printf(
        "[MOVE ASSIGNMENT] close_count=%d "
        "close_fail_count=%d\n",
        FileGuard::close_count(),
        FileGuard::close_fail_count()
    );

    std::printf(
        "[MOVE ASSIGNMENT] %s\n",
        passed ? "PASS" : "FAIL"
    );

    return passed;
}



bool test_self_move() {
    const int before = FileGuard::close_count();
    const int before_fail = FileGuard::close_fail_count();

    bool resource_preserved = false;
    bool no_close_during_assignment = false;
    bool write_ok = false;

    {
        FileGuard guard(
            "artifacts/w2-cpp-3-self-move.txt"
        );

        std::FILE* original = guard.get();
        const int before_assignment = FileGuard::close_count();

        guard = std::move(guard);

        resource_preserved =
            guard.get() != nullptr &&
            guard.get() == original;

        no_close_during_assignment =
            FileGuard::close_count() == before_assignment;

        write_ok = std::fputs(
            "self move test\n",
            guard.get()
        ) >= 0;
    }

    const bool closed_once =
        FileGuard::close_count() == before + 1;

    const bool close_ok =
        FileGuard::close_fail_count() == before_fail;

    const bool passed =
        resource_preserved &&
        no_close_during_assignment &&
        write_ok &&
        closed_once &&
        close_ok;

    std::printf(
        "[SELF MOVE] preserved=%s no_early_close=%s write=%s\n",
        resource_preserved ? "yes" : "no",
        no_close_during_assignment ? "yes" : "no",
        write_ok ? "yes" : "no"
    );

    std::printf(
        "[SELF MOVE] %s\n",
        passed ? "PASS" : "FAIL"
    );

    return passed;
}


bool test_empty_source_assignment() {
    const int before = FileGuard::close_count();
    const int before_fail = FileGuard::close_fail_count();

    bool source_empty = false;
    bool target_empty = false;
    bool owner_valid = false;
    bool old_resource_released = false;
    bool owner_write_ok = false;

    {
        FileGuard source(
            "artifacts/w2-cpp-3-empty-source.txt"
        );

        std::FILE* original = source.get();

        // 将资源转交给 owner，使 source 变成空对象。
        FileGuard owner(std::move(source));

        source_empty = (source.get() == nullptr);
        owner_valid =
            owner.get() != nullptr &&
            owner.get() == original;

        FileGuard target(
            "artifacts/w2-cpp-3-empty-target-old.txt"
        );

        // 将空源对象移动赋值给一个已有资源的目标。
        target = std::move(source);

        source_empty =
            source_empty && source.get() == nullptr;

        target_empty = (target.get() == nullptr);

        old_resource_released =
            FileGuard::close_count() == before + 1;

        // 原资源仍然由 owner 持有。
        owner_write_ok = std::fputs(
            "empty source assignment test\n",
            owner.get()
        ) >= 0;
    }

    const bool closed_twice =
        FileGuard::close_count() == before + 2;

    const bool close_ok =
        FileGuard::close_fail_count() == before_fail;

    const bool passed =
        source_empty &&
        target_empty &&
        owner_valid &&
        old_resource_released &&
        owner_write_ok &&
        closed_twice &&
        close_ok;

    std::printf(
        "[EMPTY SOURCE] source_empty=%s target_empty=%s "
        "owner_valid=%s old_resource_released=%s\n",
        source_empty ? "yes" : "no",
        target_empty ? "yes" : "no",
        owner_valid ? "yes" : "no",
        old_resource_released ? "yes" : "no"
    );

    std::printf(
        "[EMPTY SOURCE] %s\n",
        passed ? "PASS" : "FAIL"
    );

    return passed;
}


bool test_vector_move() {
    const int before = FileGuard::close_count();
    const int before_fail = FileGuard::close_fail_count();

    bool capacity_grew = false;
    bool first_resource_preserved = false;
    bool all_resources_valid = false;
    bool move_count_ok = false;
    bool write_ok = false;

    int expected_close_increment = 0;
    int actual_move_increment = 0;

    {
        std::vector<FileGuard> files;

        files.reserve(1);

        const std::size_t fill_count = files.capacity();

        // 填满当前容量，确保下一次 emplace_back 触发扩容。
        for (std::size_t i = 0; i < fill_count; ++i) {
            char filename[128];

            std::snprintf(
                filename,
                sizeof(filename),
                "artifacts/w2-cpp-3-vector-%zu.txt",
                i
            );

            files.emplace_back(filename);
        }

        const std::size_t old_capacity = files.capacity();
        const std::size_t old_size = files.size();

        std::FILE* first_resource = files[0].get();

        const int moves_before =
            FileGuard::move_construct_count();

        char extra_filename[128];

        std::snprintf(
            extra_filename,
            sizeof(extra_filename),
            "artifacts/w2-cpp-3-vector-extra.txt"
        );

        // 触发 vector 扩容。
        files.emplace_back(extra_filename);

        capacity_grew =
            files.capacity() > old_capacity;

        first_resource_preserved =
            files[0].get() == first_resource;

        all_resources_valid = true;

        for (const auto& item : files) {
            if (item.get() == nullptr) {
                all_resources_valid = false;
                break;
            }
        }

        actual_move_increment =
            FileGuard::move_construct_count() - moves_before;

        move_count_ok =
            actual_move_increment == static_cast<int>(old_size);

        expected_close_increment =
            static_cast<int>(files.size());

        write_ok =
            std::fputs("vector first\n", files[0].get()) >= 0 &&
            std::fputs(
                "vector extra\n",
                files.back().get()
            ) >= 0;
    }

    const bool close_count_ok =
        FileGuard::close_count() ==
        before + expected_close_increment;

    const bool close_ok =
        FileGuard::close_fail_count() == before_fail;

    const bool passed =
        capacity_grew &&
        first_resource_preserved &&
        all_resources_valid &&
        move_count_ok &&
        write_ok &&
        close_count_ok &&
        close_ok;

    std::printf(
        "[VECTOR] capacity_grew=%s first_resource_preserved=%s "
        "all_valid=%s\n",
        capacity_grew ? "yes" : "no",
        first_resource_preserved ? "yes" : "no",
        all_resources_valid ? "yes" : "no"
    );

    std::printf(
        "[VECTOR] move_count=%d expected=%d\n",
        actual_move_increment,
        expected_close_increment - 1
    );

    std::printf(
        "[VECTOR] %s\n",
        passed ? "PASS" : "FAIL"
    );

    return passed;
}

int main() {
    const bool ctor = test_move_constructor();
    const bool assignment = test_move_assignment();
    const bool self_move = test_self_move();
    const bool empty_source = test_empty_source_assignment();
    const bool vector_move = test_vector_move();

    const bool all_passed =
        ctor &&
        assignment &&
        self_move &&
        empty_source &&
        vector_move;

    std::printf(
        "\n=== W2-C++-3 RESULT: %s ===\n",
        all_passed ? "PASS" : "FAIL"
    );

    std::printf(
        "TOTAL_CLOSE_COUNT=%d\n",
        FileGuard::close_count()
    );

    std::printf(
        "TOTAL_CLOSE_FAIL_COUNT=%d\n",
        FileGuard::close_fail_count()
    );

    return all_passed ? 0 : 1;
}
