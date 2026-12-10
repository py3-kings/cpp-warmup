# W2-C++-5：文件资源封装接口契约

## 1. 实验目标

明确文件资源封装器的所有权、复制、移动、
空状态、失败行为及测试约束。

主要实现：

- labs/w02/movable_file.cpp
- tests/resource_cases.cpp
- CMakeLists.txt

## 2. FileGuard 接口

```cpp
explicit FileGuard(const char* path);

~FileGuard() noexcept;

FileGuard(const FileGuard&) = delete;
FileGuard& operator=(const FileGuard&) = delete;

FileGuard(FileGuard&& other) noexcept;
FileGuard& operator=(FileGuard&& other) noexcept;

std::FILE* get() const noexcept;
bool is_open() const noexcept;

static int close_count() noexcept;
static int close_fail_count() noexcept;
static int move_construct_count() noexcept;
```

## 3. 所有权契约

FileGuard 独占其持有的文件资源。

成功获取的资源必须最终恰好执行一次关闭操作。

调用者不得通过 get() 返回的指针手动 fclose。

get() 返回借用指针，不转移所有权。

## 4. 复制契约

复制构造和复制赋值均使用 = delete。

禁止两个 FileGuard 对象通过复制共同持有
同一个文件资源，避免重复释放。

错误的复制操作应在编译期被拒绝。

## 5. 移动契约

移动构造接管源对象的文件资源，
并将源对象置空。

移动赋值首先释放目标对象原有资源，
再接管源对象资源，并将源对象置空。

移动构造和移动赋值均声明为 noexcept。

自移动赋值保持原资源不变。

## 6. 空状态契约

file_ == nullptr 表示不持有文件资源。

空状态可以由移动操作产生。

当前 FileGuard 未提供无参数构造函数。

空对象允许：

- 析构。
- 移动操作。
- 调用 get()。
- 调用 is_open()。

空对象不得用于实际文件读写。

空状态下：

- get() 返回 nullptr。
- is_open() 返回 false。
- 析构时不执行 fclose。

## 7. 打开失败行为

构造函数使用 fopen(path, "w") 打开文件。

调用者应提供有效的路径字符串。

打开失败时抛出 std::system_error，
不产生一个成功构造的 FileGuard 对象。

注意："w" 模式可能截断已有文件，
实验必须使用专用输出文件。

## 8. 析构与关闭失败行为

析构函数声明为 noexcept。

非空对象析构时调用 fclose。

close_count 记录关闭操作次数。

close_fail_count 记录 fclose 失败次数。

关闭失败不通过析构函数抛出异常。

关闭次数正确不代表所有文件写入均成功，
仍需检查写入操作及 fclose 的返回值。

## 9. 只读查询接口

```cpp
bool is_open() const noexcept {
    return file_ != nullptr;
}
```

is_open() 只返回是否持有非空资源指针。

不转移所有权，不暴露底层指针，
不修改对象状态，也不执行资源释放。

它不是对底层文件系统或外部资源有效性的
独立检测。

## 10. 使用示例

以下示例适用于当前 FileGuard 定义所在的源文件。
应在存在 artifacts 目录的工作目录中运行。

```cpp
void resource_usage_example() {
    FileGuard source("artifacts/resource-example.txt");

    if (!source.is_open()) {
        return;
    }

    FileGuard target(std::move(source));

    if (target.is_open() && !source.is_open()) {
        std::fputs("resource example\n", target.get());
    }

    // 不手动调用 fclose。
    // target 析构时自动关闭资源。
}
```

该示例用于说明接口调用方式，
并非本次单独执行的测试证据。

## 11. CTest 注册

自定义 FileGuard 移动语义测试：

- Target: w2_movable_file
- Test: w2_cpp_3_movable_file

unique_ptr 独立资源测试：

- Target: w2_resource_cases
- Test: w2_cpp_4_resource_cases

当前工程已注册 11 项 CTest。

保留现有测试名称，不重复注册相同测试。

## 12. 独立变式：is_open

预测：

- 移动前 source 持有资源。
- 移动后 source 为空。
- 移动后 target 持有资源。
- 查询操作不增加关闭次数。

实际输出：

```text
[IS_OPEN] before_move=1 source_empty=1 target_open=1 query_no_close=1
TOTAL_CLOSE_COUNT=8
TOTAL_CLOSE_FAIL_COUNT=0
BUILD_RC=0
CTEST_RC=0
```

实际 CTest 结果：1/1 passed。

预测与实际结果一致。

## 13. 编译期约束

- 禁止复制构造。
- 禁止复制赋值。
- 移动构造声明为 noexcept。
- 移动赋值声明为 noexcept。
- is_open 可以通过 const 对象调用。
- is_open 返回 bool。
- is_open 声明为 noexcept。

通过 = delete、类型特征和 static_assert
检查接口约束。

## 14. 运行时约束

- 文件是否成功打开。
- 移动后源对象是否为空。
- 目标对象是否正确接管资源。
- 资源关闭次数是否正确。
- 文件关闭操作是否成功。
- 查询操作是否改变资源状态。
- 异常发生时资源是否得到释放。

这些行为需要实际测试，不能仅由函数声明证明。

## 15. 已知限制

tests/resource_cases.cpp 使用：

std::unique_ptr<std::FILE, CountingCloser>

该测试验证独占所有权和异常安全行为，
不是直接对 FileGuard 进行异常注入。

CountingCloser 的关闭计数不能单独证明
fclose 执行成功。

当前 FileGuard 尚未抽取为可复用的独立头文件。

本次没有使用 Valgrind 或 AddressSanitizer。

## 16. 证据位置

docs/evidence/w02/w2-cpp-5-query-build.log

docs/evidence/w02/w2-cpp-5-query-ctest.log

## 17. TODO

- [x] CMake 配置。
- [x] CTest 注册检查：11 项。
- [x] 资源测试：1/1 passed。
- [x] is_open 接口实现。
- [x] is_open 编译期检查。
- [x] is_open 运行时检查。
- [x] 独立变式预测对照。
- [x] 编写资源接口契约。
- [x] 编写使用示例。
- [x] CTest 断言故障注入。
- [x] 恢复正确断言。
- [x] build-resource 独立构建。
- [x] 完整 CTest 回归及数量记录。
- [ ] 独立理解检查。
- [ ] GitHub 提交。


## 18. 最终工程验收

### 18.1 正常路径

CONFIGURE_RC=0
CTEST_LIST_RC=0
TEST_COUNT=11

资源测试：
BUILD_RC=0
RESOURCE_CTEST_RC=0
1/1 passed

### 18.2 CTest 故障注入

临时反转正常资源关闭断言。

FAULT_BUILD_RC=0
FAULT_CTEST_RC=8
FAULT_DETECTION=PASS

实际错误信息：

[TEST FAILED] intentional fault: normal close assertion inverted

断言位置：tests/resource_cases.cpp 第66行（故障版本）。

证明 CTest 可以检测运行时断言失败。

### 18.3 故障恢复与排错

SOURCE_RESTORE=PASS
RESTORED_BUILD_RC=0
RESTORED_CTEST_RC=8

首次恢复后测试仍失败。

构建过程出现 Clock skew detected 警告。

核对正确断言并使用 --clean-first
重新构建后：

RECOVERY_BUILD_RC=0
RECOVERY_CTEST_RC=0
RECOVERY_ACCEPTANCE=PASS

恢复问题已经解决。
具体根因尚未通过独立实验确认。

### 18.4 全新构建目录复现

构建目录：build-resource

环境：
- WSL Ubuntu
- Linux G++
- C++17
- CMake
- Unix Makefiles
- Debug

实际结果：

FRESH_BUILD_DIRECTORY=PASS
CONFIGURE_RC=0
FULL_BUILD_RC=0
CTEST_LIST_RC=0
TEST_COUNT=11
FULL_CTEST_RC=0
FRESH_BUILD_ACCEPTANCE=PASS

完整 CTest：11/11 passed。

### 18.5 工程结论

现有 CMake 测试注册有效，无需重复添加。

正常路径、故障检测、故障恢复、
独立变式和全新目录构建均已通过。

ENGINEERING_ACCEPTANCE=PASS

## 19. 补充证据文件

证据目录：docs/evidence/w02/

- w2-cpp-5-query-build.log
- w2-cpp-5-query-ctest.log
- w2-cpp-5-fault-location.log
- w2-cpp-5-fault-build.log
- w2-cpp-5-fault-ctest.log
- w2-cpp-5-restored-build.log
- w2-cpp-5-restored-ctest.log
- w2-cpp-5-recovery-build.log
- w2-cpp-5-recovery-ctest.log
- w2-cpp-5-fresh-configure.log
- w2-cpp-5-fresh-build.log
- w2-cpp-5-fresh-list.log
- w2-cpp-5-fresh-ctest.log

保留首次恢复失败日志，不删除失败证据。

## 20. 独立理解检查

### 问题一：哪些约束可以在编译期检查？

TODO：独立回答。

### 问题二：哪些资源行为必须在运行时检查？

TODO：独立回答。

### 问题三：边界输入下必须保持什么资源不变量？

TODO：独立回答。

## 21. GitHub 交付

Repository: py3-kings/cpp-warmup

GITHUB_DELIVERY=PENDING
