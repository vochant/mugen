# 自定义和手动工作流

当标准工作流不适合题目时，可以提供自定义 workflow；如果只想使用 IO、配置和随机工具，也可以完全手动管理流程。

## 自定义工作流

工作流是如下形式的函数：

```cpp
bool workflow(const std::string& in, const std::string& out, int id);
```

它接收输入文件路径、输出文件路径和测试点编号，并返回该测试点是否成功。

示例：

```cpp
#include "gen-control.h"

bool my_workflow(const std::string& in, const std::string& out, int id) {
    std::cerr << "case #" << id << ": " << in << " -> " << out << '\n';

    // 运行任意程序。
    // 这个例子运行 ./std，并将 stdin 重定向到 in、stdout 重定向到 out。
    return eval(execname("std"), {}, in, out);
}

void gen_case(testconfig& c, testdata& d) {
    int n;
    c.get(n);
    d.line(n);
}

int main() {
    problem("sample", my_workflow);

    testconfig c(_config);
    each_eval_with(c, _in, _ans, gen_case);
}
```

当标准工作流不够用时，可以使用自定义工作流，例如题目需要多个输出文件、特殊后处理或非标准答案生成过程。
## 无工作流：手动管理流程

程序也可以只使用 mugen 的 config 解析、数据写出、随机数和工具函数。此时只调用：

```cpp
problem("name");
```

不要调用 `eval_with` 或 `each_eval_with`，因为它们需要启用工作流。

示例：

```cpp
#include "gen-io.h"
#include "gen-random.h"

int main() {
    problem("manual");

    testconfig c(_config);

    eachconfig(c, [](testconfig& c, int id) {
        int l, r;
        c.get(l, r);

        testdata d(_in(id));
        d.line(randInt(l, r), randInt(l, r));
    });
}
```

这种模式适合自行管理答案生成流程，或者当前程序只负责写输入文件。
