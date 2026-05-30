# 概览

本页说明 mugen 的定位、非目标和推荐目录布局。

## mugen 是什么

mugen 是一个小型、头文件式的数据生成工具库，用于编写数据生成器和本地生成流程。

它提供：

- 用于写出 `.in`、`.out`、`.ans` 文件的简单 IO 辅助类；
- 用于批量生成数据的 config 文件解析；
- 常用随机数和生成器工具；
- 用于运行可信程序的轻量执行器；
- 一套标准工作流，用于：
  - 生成输入；
  - 验证输入；
  - 运行标准程序；
  - 检查答案；
  - 运行其他程序；
  - 用 checker/judger 判断输出。

一个典型用法是：

```text
source/problem/
  gen.cpp
  std.cpp
  problem.config
```

运行生成器后，mugen 将最终数据写入：

```text
data/problem/
  problem1.in
  problem1.ans
  problem2.in
  problem2.ans
  ...
```
## mugen 不是什么

mugen **不是**评测机沙箱。

它不会试图完整防护恶意程序。特别是，它不提供严格的 syscall 沙箱、硬 RSS 内存限制、cgroup 隔离、seccomp 过滤、Windows Job Object 隔离或完整的进程树控制。

执行器面向可信程序，例如你自己的标准程序、validator、checker 和本地 stress 程序。它包含超时处理，可以防止意外死循环卡住整个生成过程，但它不能替代真正的在线评测 runner。
## 推荐源码布局

推荐路径是：

```text
source/problem/
```

如果比赛有多轮或分组，也可以使用：

```text
source/round/problem/
```

例如：

```text
source/
  round1/
    a/
      gen.cpp
      std.cpp
      a.config
    b/
      gen.cpp
      std.cpp
      b.config
```

生成并安装后的数据应放在：

```text
data/name/
```

其中 `name` 是题目名。

例如题目 `a` 应输出到：

```text
data/a/
```

mugen 设计目标是小而容易修改。它假设每个生成器进程只有一个活跃题目，并使用全局状态保存当前题目名、工作流、注册的生成器和标准工作流组件。

这对普通出题脚本很方便，但不适合在同一个进程中并发管理多个独立题目。
