# W2-C++-4：补异常路径测试

## 1. 实验目标

模拟打开失败、中途抛异常和空资源，
验证文件资源封装的所有权不变量。

使用 std::unique_ptr<std::FILE, CountingCloser>
和可注入的关闭计数器进行独立测试。

## 2. 测试场景

| 场景 | 预期关闭次数 | 实际结果 |
|---|---:|---|
| 正常打开并析构 | 1 | PASS |
| 打开后抛异常 | 1 | PASS |
| 打开失败 | 0 | PASS |
| 空对象析构 | 0 | PASS |
| 移动赋值释放目标旧资源 | 1 | PASS |
| 移动赋值后释放转移资源 | 1 | PASS |

## 3. 移动赋值独立变式

资源 A 由 target 持有。
资源 B 由 source 持有。

移动赋值之前：
target_close_count=0
source_close_count=0

移动赋值之后：
target_close_count=1
source_close_count=0
source 为空，target 接管 B。

两个对象析构之后：
target_close_count=1
source_close_count=1

实际结果：
[MOVE ASSIGNMENT FINAL]
target_close_count=1 expected=1
source_close_count=1 expected=1

结论：资源指针和删除器状态均正确转移。

## 4. 故障注入实验

故意修改 CountingCloser：
不调用 fclose，也不增加关闭计数。

首次编译尝试因源文件包含全角空格失败：
COMPILE_RC=1。

修正全角空格后，故意破坏版本运行：

[NORMAL CLOSE] close_count=0 expected=1
[TEST FAILED] normal close count must equal 1

FAULT_INJECTION_RUN_RC=1

结论：测试能够发现资源释放缺陷。

随后恢复正确 CountingCloser。

恢复版本：
[NORMAL CLOSE] close_count=1 expected=1
[OPEN FAILURE] close_count=0 expected=0
[EMPTY DESTRUCTOR] close_count=0 expected=0
[MOVE ASSIGNMENT FINAL]
target_close_count=1 expected=1
source_close_count=1 expected=1

RESTORED_RUN_RC=0

注意：修正全角空格后的故障注入编译返回码未单独留存。
故障注入首次编译失败与后续测试运行失败应分别记录。

## 5. CMake 集成

目标：
w2_resource_cases

CTest：
w2_cpp_4_resource_cases

CMake Configure：
CONFIGURE_RC=0

独立目标编译：
BUILD_RC=0

独立 CTest：
1/1 passed
CTEST_RC=0

完整工程编译：
FULL_BUILD_RC=0

完整 CTest：
11/11 passed
0 tests failed
FULL_CTEST_RC=0

## 6. 核心资源不变量

1. 成功获取的资源恰好释放一次。
2. 打开失败时不能释放未获得的资源。
3. 空对象析构不执行资源释放。
4. 异常发生后，已经获得的资源仍须自动释放。
5. 移动后源对象为空。
6. 移动赋值必须释放目标旧资源。
7. 转移后的资源最终只能释放一次。

## 7. 理解检查

TODO：
用自己的语言回答：

为什么仅检查进程退出码不足以证明资源所有权正确？

如果把正常输入换成边界输入，哪条资源释放不变量必须仍然成立？

## 8. 证据文件

docs/evidence/w02/

包括：
正常路径、异常路径、打开失败、空对象、
移动赋值、故障注入、恢复版本、
CMake Configure、Build 和 CTest 日志。

## 9. 已知限制

本实验采用独立 unique_ptr 测试删除器，
验证资源所有权及异常安全行为。

没有直接对 W2-C++-3 的 FileGuard 类进行
独立异常注入测试。

本次没有使用 Valgrind 或 AddressSanitizer
进行额外的运行时泄漏检测。

## 10. TODO

1. 完成理解检查的独立书面回答。
2. GitHub 提交。
