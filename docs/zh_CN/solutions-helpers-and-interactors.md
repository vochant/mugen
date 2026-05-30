# 其他程序、辅助程序和交互器

本页集中说明 `PT_SOLUTION`、`PT_HELPER` 和 `PT_INTERACTOR`，避免标准流程主体过长。

## 其他程序

添加另一个程序：

```cpp
std_config(PT_SOLUTION, std::pair{file_name_func, execname("other")});
```

示例：

```cpp
std_config(PT_SOLUTION, std::pair{
    _suf("out.other"),
    execname("other")
});
```

函数型程序：

```cpp
std_config(PT_SOLUTION, std::pair{
    _suf("out.other"),
    [](testreader& in, testdata& out) {
        long long a, b;
        in.get(a, b);
        out.line(a + b + 1);
    }
});
```
## 辅助程序

辅助程序用于题目制作过程中的额外任务，不属于标准程序 / checker / judger 流程。常见用途包括生成数据概要、格式化文本、转换数据、生成辅助报告等。

程序型辅助程序通过 `PT_HELPER` 配置，只接收命令行参数。mugen 不会为它重定向 stdin/stdout；如果需要读写文件，应该由辅助程序自己管理。

示例：

```cpp
std_config(PT_HELPER, std::pair{
    [](int id) { return std::vector<std::string>{"--case", std::to_string(id)}; },
    execname("summary")
});
```

函数型辅助程序则直接接收参数向量，由你自己处理：

```cpp
std_config(PT_HELPER, std::pair{
    [](int id) { return std::vector<std::string>{"--case", std::to_string(id)}; },
    [](std::vector<std::string> args) {
        // 自己处理 args。
    }
});
```
## 交互器

交互器是 IO 交互程序，通过 `PT_INTERACTOR` 配置：

```cpp
std_config(PT_INTERACTOR, execname("interactor"));
```

交互器通过 stdin/stdout 与选手程序通信。mugen 会用 `eval_interactive(interactor, program, args)` 同时运行两者，并分别检查两边的结果。只有当两个进程都正常退出、退出码为 `0`，并且都通过各自的时间 / 内存检查时，交互评测才算成功。

当存在交互器时，不支持函数型 solution：后续的其他程序必须是程序型。这与实际工作流实现一致，因为交互器和选手程序是分别启动的。

如果你的交互逻辑是函数式的，不要试图把它塞进 `PT_INTERACTOR`。请自己拼装 grader 和 program，在自己的 C++ 代码里直接组合交互逻辑，并把 grader 的头文件 / 实现包含进来。mugen 只提供程序型交互器，不提供函数型 `PT_INTERACTOR` 模式。

交互评测的两侧 detail 会分别保存，可通过 `last_eval_interactive_details()`、`last_eval_interactor_detail()` 和 `last_eval_program_detail()` 查看。

如果程序和交互器都正常退出，并且配置了 interactor，那么 mugen 仍会优先纳入 interactor 的结果，即使没有 judger 也是如此。返回非零值通常表示答案错误，或者是 interactor 自身出了问题。
