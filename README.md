# mugen

English | [简体中文](README.zh_CN.md)

mugen is a lightweight C++ helper library for competitive-programming problem setting. It helps problem authors write local data generators, parse case configs, generate `.in` / `.ans` files, run trusted standard solutions, validate inputs, and check generated outputs.

mugen is designed for local problem-data production rather than online-judge sandboxing. Its process runner can detect common failures such as timeouts, but it does not provide strict syscall isolation, cgroups, seccomp, hard RSS limits, or full process-tree containment.

## Typical layout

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

## Minimal workflow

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

## Manual

- [Manual index](docs/en/README.md)
- [Overview](docs/en/overview.md)
- [Quick start](docs/en/quick-start.md)
- [Standard workflow](docs/en/standard-workflow.md)
- [API reference](docs/en/api-core.md)
