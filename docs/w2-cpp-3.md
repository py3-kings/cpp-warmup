# W2-C++-3：实现移动语义

## 1. 实验目标

实现不可复制、可以移动的 FILE* 资源包装器 FileGuard。

要求：
- 禁止复制构造和复制赋值。
- noexcept 移动构造。
- noexcept 移动赋值。
- 移动后源对象为空。
- 移动赋值释放目标原有资源。
- 自移动不损坏资源。
- 空源对象可以安全参与移动赋值。
- 每个成功打开的资源恰好关闭一次。

## 2. 实现接口

资源成员：
std::FILE* file_ = nullptr;

复制操作：
FileGuard(const FileGuard&) = delete;
FileGuard& operator=(const FileGuard&) = delete;

移动构造：
使用 std::exchange(other.file_, nullptr) 转移资源。

移动赋值：
1. 判断 this != &other。
2. 关闭目标原有 FILE*。
3. 使用 std::exchange 接管源资源。
4. 源对象变为空。
5. 返回 *this。

析构函数仅在 file_ 非空时调用 fclose。

## 3. 实际编译命令

g++ -std=c++17 -g -pthread -I include \
    labs/w02/movable_file.cpp \
    -o artifacts/w2-cpp-3

实际结果：
COMPILE_RC=0

运行命令：
timeout 15s ./artifacts/w2-cpp-3

实际结果：
RUN_RC=0

## 4. 实际实验结果

移动构造：
[MOVE CONSTRUCTOR] PASS

普通移动赋值：
source_empty=yes
target_valid=yes
resource_transferred=yes
old_resource_released=yes
write=yes
[MOVE ASSIGNMENT] PASS

自移动：
preserved=yes
no_early_close=yes
write=yes
[SELF MOVE] PASS

空源移动赋值：
source_empty=yes
target_empty=yes
owner_valid=yes
old_resource_released=yes
[EMPTY SOURCE] PASS

vector 扩容：
capacity_grew=yes
first_resource_preserved=yes
all_valid=yes
move_count=1 expected=1
[VECTOR] PASS

最终资源统计：
TOTAL_CLOSE_COUNT=8
TOTAL_CLOSE_FAIL_COUNT=0

最终结果：
=== W2-C++-3 RESULT: PASS ===
RUN_RC=0

## 5. CMake 与 CTest

目标：
w2_movable_file

CTest：
w2_cpp_3_movable_file

实际结果：
100% tests passed, 0 tests failed out of 1
CTEST_RC=0
CMAKE_INTEGRATION=PASS

证据：
docs/evidence/w02/w2-cpp-3-manual-run.log
docs/evidence/w02/w2-cpp-3-cmake-ctest.log

## 6. 原理笔记

std::move 本身不执行资源转移。

std::move 的作用是将表达式转换为右值引用语义，使其可以匹配移动构造函数或移动赋值运算符。

真正执行资源转移的是 FileGuard 的移动构造函数或移动赋值运算符。

本实验通过：
std::exchange(other.file_, nullptr)

将原始 FILE* 交给目标对象，同时清空源对象。

资源所有权不变量：
同一个非空 FILE* 在任何时刻只能由一个 FileGuard 对象拥有。

自移动时：
this == &other，因此跳过释放和接管操作，原资源保持不变。

空源移动赋值时：
目标原有资源被释放，源为空，因此目标最终为空。

vector 变式：
vector 扩容时需要将已有元素转移到新存储区。
本次实际观察到：
capacity_grew=yes
move_count=1 expected=1

noexcept 移动构造有助于 vector 在扩容时选择移动操作，并维持异常安全保证。

## 7. 未完成的学习事项

1. vector 实验没有在编码前独立保存预测，不能追认成事前预测。
2. 需要独立用自己的语言解释 std::move 与真正资源转移的区别。
3. 可以进一步尝试使用 GDB 观察移动构造和移动赋值的调用顺序。

以上事项不影响本次代码及 CTest 已通过的结果。
