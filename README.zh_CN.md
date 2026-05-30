# mugen

[English](README.md) | 简体中文

mugen 是一个面向算法竞赛出题的数据生成辅助库，使用 C++ 编写。它用于在本地编写数据生成器、解析测试点配置、生成 `.in` / `.ans` 文件、运行可信标准程序、验证输入并检查生成输出。

mugen 面向的是本地题目数据制作，而不是在线评测沙箱。它的执行器可以处理超时等常见问题，但不提供严格 syscall 隔离、cgroup、seccomp、硬 RSS 限制或完整进程树控制。

## 典型目录

```text
source/problem/
  gen.cpp
  std.cpp
  problem.config

data/problem/
  problem1.in
  problem1.ans
  problem2.in
  problem2.ans
```

## 最小工作流

```cpp
#include "gen-control.h"
#include "gen-random.h"

void gen_case(testconfig& c, testdata& d) {
    int l, r;
    c.get(l, r);
    d.line(randInt(l, r), randInt(l, r));
}

int main() {
    problem("aplusb", _std);
    std_config(PT_STD, execname("std"));

    testconfig c(_config);
    each_eval_with(c, _in, _ans, gen_case);
}
```

## 手册

- [手册目录](docs/zh_CN/README.md)
- [概览](docs/zh_CN/overview.md)
- [快速开始](docs/zh_CN/quick-start.md)
- [标准工作流](docs/zh_CN/standard-workflow.md)
- [API 参考](docs/zh_CN/api-core.md)
