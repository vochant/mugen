# testlib 兼容说明

本页整理 checker、judger、validator 和 interactor 与 testlib 风格调用的关系。

mugen 可以直接复用常见的 testlib 风格的 checker、validator 与 interactor，但有几个兼容细节需要说明：

## Checker / Judger

常见的 testlib checker 参数顺序为：

```text
checker input output answer
```

mugen 的程序型 judger/检查器 ABI 采用相同的约定：

```text
judger input output answer
```

因此普通的 testlib checker 通常可以不经修改，直接作为 `PT_JUDGER`（或在需要时作为 `PT_CHECKER` 的程序实现）使用。返回码语义同 testlib：返回 `0` 表示 accepted，返回非零表示 rejected 或者 judger 出错；日志会保留原始退出码以便排查。

如果设置：

```cpp
std_config(OP_CHECKER_COMPATIBLE, false);
```

则 `PT_CHECKER` 的程序调用改为两参数（`input output`），这会使其不再兼容典型 testlib checker 的三参数接口。
## Validator

validator 通常以读取标准输入的方式工作（testlib 风格的 validator 常用此模式）。mugen 调用 validator 时会把输入文件重定向到其 stdin，例如：

```text
validator < input.in
```

因此遵循 testlib stdin 重定向约定的 validator 可以直接作为 `PT_VALIDATOR` 使用。判定规则与其他程序一致：退出码 `0` 表示通过，非零表示验证失败或 validator 自身出错。

如果设置：

```cpp
std_config(OP_VALIDATOR_BY_ARG, true);
```

则 validator 改为 `validator input.in` 的 argv 传参方式，这不再是典型 testlib validator 的 stdin 调用形态。
## Interactor

mugen 的交互器实现兼容“简单的” testlib 风格 interactor，即以 `input output answer` 三个位置参数运行的交互器（常见的 in/out/ans 格式）。mugen 会把两个进程通过管道连接：interactor 的 stdout 对接选手程序的 stdin，选手程序的 stdout 对接 interactor 的 stdin，三者仍使用 `input` / `output` / `answer` 文件路径作为参数：

```text
interactor input output answer
program
```

注意事项：

- mugen 当前不支持 testlib 的某些扩展选项（例如 `result` 文件或 `-appes` 等参数），也不支持把交互器作为函数式解法（必须是可执行程序）。
- 当使用 interactor 时，建议确保交互器与被测程序都作为独立可执行文件运行，并遵循上述参数约定。

---

mugen 不试图覆盖 testlib 的所有变体；以上兼容路径覆盖常见的 checker/validator/interactor 使用场景，并在遇到非标准参数或行为时保留了原始退出码和日志以便诊断。
