# 标准工作流

本页说明 `_std` 工作流，以及标准程序、validator、checker 和 judger 的配置方式。

标准工作流通过以下方式启用：

```cpp
problem("name", _std);
```

它面向普通题目的数据生成流程：

1. 生成输入；
2. 可选地验证输入；
3. 运行标准程序；
4. 可选地检查标准输出；
5. 可选地运行其他程序，包括已知错解；
6. 可选地使用 judger/checker 判断生成的输出。

## 配置组件

使用：

```cpp
std_config(type, value);
```

其中 `type` 是：

```cpp
PT_STD
PT_VALIDATOR
PT_CHECKER
PT_JUDGER
PT_SOLUTION
PT_HELPER
PT_INTERACTOR
OP_CHECKER_COMPATIBLE
OP_VALIDATOR_BY_ARG
```

说明：

- `PT_*` 是标准工作流组件配置；
- `OP_*` 是标准工作流行为开关；
- `OP_CHECKER_COMPATIBLE` 默认 `true`，控制程序型 checker 是否采用 testlib 兼容的三参数调用；
- `OP_VALIDATOR_BY_ARG` 默认 `false`，控制程序型 validator 是用 stdin 还是 argv 传入输入文件。
## 标准程序

程序型标准程序：

```cpp
std_config(PT_STD, execname("std"));
```

函数型标准程序：

```cpp
std_config(PT_STD, [](testreader& in, testdata& out) {
    long long a, b;
    in.get(a, b);
    out.line(a + b);
});
```

`PT_STD` 是后续流程的答案生成来源。它可以是程序，也可以是函数；它不一定要是完整的参考实现，但如果你要继续运行 checker、judger 或其他程序，`PT_STD` 不能是 `_none`。即使标准答案步骤什么也不做，也仍然需要配置 `PT_STD`。

禁用标准程序：

```cpp
std_config(PT_STD, _none);
```

如果没有配置 `PT_STD`，`_std` 会尝试使用默认可执行文件：

```cpp
execname(problemName)
```
## Validator

程序型 validator：

```cpp
std_config(PT_VALIDATOR, execname("validator"));
```

函数型 validator：

```cpp
std_config(PT_VALIDATOR, [](testreader& in) -> bool {
    int n;
    in.get(n);
    return 1 <= n && n <= 100000;
});
```

程序型 validator ABI：

```text
validator < input.in
```

可通过以下配置切换为 argv 传参：

```cpp
std_config(OP_VALIDATOR_BY_ARG, true);
```

切换后程序型 validator ABI 为：

```text
validator input.in
```

退出码 `0` 表示合法。非零表示数据非法或 validator 失败。
## Checker

程序型 checker：

```cpp
std_config(PT_CHECKER, execname("checker"));
```

函数型 checker：

```cpp
std_config(PT_CHECKER, [](testreader& in, testreader& out) -> bool {
    // 返回 true 表示生成答案被接受。
    return true;
});
```

程序型 checker ABI：

```text
checker input.in output.out output.out
```

这与常见的 testlib checker 调用方式（`checker input output answer`）一致，但 mugen 会保证第二个和第三个参数始终是同一个文件。如果你自己实现 checker，可以直接忽略第三个参数。

可通过以下配置关闭 testlib 兼容调用：

```cpp
std_config(OP_CHECKER_COMPATIBLE, false);
```

关闭后程序型 checker ABI 为：

```text
checker input.in output.out
```

退出码 `0` 表示接受。非零表示拒绝。
## Judger

程序型 judger：

```cpp
std_config(PT_JUDGER, execname("checker"));
```

函数型 judger：

```cpp
std_config(PT_JUDGER, [](testreader& in, testreader& out, testreader& ans) -> bool {
    // 返回 true 表示 out 相对 ans 被接受。
    return false;
});
```

程序型 judger ABI：

```text
judger input.in output.out answer.out
```

这与常见 testlib checker 参数顺序兼容：

```text
checker input output answer
```

在标准工作流中，judger 常用于测试其他程序的输出。例如，当输出来自已知错解时，退出码 `0` 表示该输出被 judger 接受，通常需要检查数据是否没有卡住这个错解。
