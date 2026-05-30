# 生成、评测和限制

本页说明如何批量生成测试点，以及 `timelimit` / `memorylimit` 的语义。

## 生成所有测试点

使用固定生成器：

```cpp
each_eval_with(c, _in, _ans, gen_case);
```

使用 config 中选择的命名生成器：

```cpp
add_gen("small", gen_small);
add_gen("large", gen_large);

each_eval_with(c, _in, _ans);
```

命名生成器形式会为每个测试点从 config 中读取一个生成器名称。
## 时间和内存检查

设置时间限制：

```cpp
timelimit(1000); // 毫秒
```

设置内存检查：

```cpp
memorylimit(262144); // KiB
```

`timelimit` 是 wall-time 检查。为了避免意外死循环永久卡住生成过程，进程可能会在内部宽限时间后被杀死。

`memorylimit` 不是硬沙箱内存上限。它会在程序结束后检查操作系统报告的峰值内存。它用于本地生成时的诊断，不用于实现评测机级别的内存隔离。
