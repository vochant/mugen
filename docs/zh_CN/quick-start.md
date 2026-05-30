# 快速开始

本页展示最常见的标准工作流写法，以及如何在 config 中选择不同生成器。

## 最小标准工作流题目

一个最小目录可以是：

```text
source/aplusb/
  gen.cpp
  std.cpp
  aplusb.config
```

示例 `aplusb.config`：

```text
Config
3
1 10
1 100
1 1000000000
```

第一个 token 必须是 `Config`。下一个整数通常表示测试点数量。剩余内容由生成器自行读取。

示例 `std.cpp`：

```cpp
#include <bits/stdc++.h>
using namespace std;

int main() {
    long long a, b;
    std::cin >> a >> b;
    std::cout << a + b << '\n';
    return 0;
}
```

示例 `gen.cpp`：

```cpp
#include "gen-control.h"
#include "gen-random.h"

void gen_case(testconfig& c, testdata& d) {
    int l, r;
    c.get(l, r);
    long long a = randInt(l, r);
    long long b = randInt(l, r);
    d.line(a, b);
}

int main() {
    problem("aplusb", _std);

    // 使用默认可执行文件名：
    //   Windows: .\aplusb.exe
    //   Unix-like: ./aplusb
    // 或者显式配置：
    std_config(PT_STD, execname("std"));

    testconfig c(_config);
    each_eval_with(c, _in, _ans, gen_case);
}
```

这会生成：

```text
aplusb1.in
aplusb1.ans
aplusb2.in
aplusb2.ans
aplusb3.in
aplusb3.ans
```

public 构建/安装脚本会将最终数据放在：

```text
data/aplusb/
```
## 带命名生成器的标准工作流

如果 config 文件需要为不同测试点选择不同生成函数，可以用 `add_gen` 注册生成器。

示例 config：

```text
Config
4
small 1 10
small 1 100
large 1 1000000000
hack  0 0
```

示例生成器：

```cpp
#include "gen-control.h"
#include "gen-random.h"

void gen_small(testconfig& c, testdata& d) {
    int l, r;
    c.get(l, r);
    d.line(randInt(l, r), randInt(l, r));
}

void gen_large(testconfig& c, testdata& d) {
    int l, r;
    c.get(l, r);
    d.line(randInt(l, r), randInt(l, r));
}

void gen_hack(testconfig& c, testdata& d) {
    int x, y;
    c.get(x, y);
    d.line(1000000000, 1000000000);
}

int main() {
    problem("aplusb", _std);
    std_config(PT_STD, execname("std"));

    add_gen("small", gen_small);
    add_gen("large", gen_large);
    add_gen("hack", gen_hack);

    testconfig c(_config);
    each_eval_with(c, _in, _ans);
}
```

这里 `each_eval_with(c, _in, _ans)` 会为每个测试点从 config 中读取生成器名称，并分发到对应函数。
