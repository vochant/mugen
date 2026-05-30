# options

`options` 用于把若干小参数压缩成一个 config token，适合给命名生成器传递短选项。

`options` 用于解析一个逗号分隔的紧凑选项 token。

当一个生成器需要若干小开关或参数，但你又希望每组配置仍然保持短小，可以使用 `options`。

一个 `options` 对象会从配置文件中读取 **一个 token**。空格会分隔配置项，所以同一个 `options` 对象中的所有选项必须写在同一个无空格 token 里。

配置文件示例：

```text
Config
4
random n=10,max=100
random n=100,max=100000,sorted
random n=1000,max=1000000000,distinct=yes
hack type=same,n=20,value=7
```
选项 token 格式是：

```text
key=value,key=value,flag
```

没有 `=` 的 token 会被视为：

```text
flag=yes
```

所以下面两种写法等价：

```text
sorted
sorted=yes
```

示例：

```cpp
#include "gen-control.h"
#include "gen-random.h"
#include "gen-util.h"

void gen_random(testconfig& c, testdata& d) {
    options opt;
    c.get(opt);

    int n = opt.iget("n", 10);
    int maxv = opt.iget("max", 100);
    bool sorted = opt.bget("sorted");
    bool distinct = opt.bget("distinct");

    std::vector<int> a;
    if (distinct) {
        for (int i = 1; i <= n; i++) a.push_back(i);
        gen_shuffle(a.begin(), a.end());
    }
    else {
        a = gen_vec<int>(n, [&](int) {
            return randInt(1, maxv);
        });
    }

    if (sorted) std::sort(a.begin(), a.end());

    d.line(n);
    d.line(a);
}

void gen_hack(testconfig& c, testdata& d) {
    options opt;
    c.get(opt);

    std::string type = opt.get("type", "same");
    int n = opt.iget("n", 1);
    int value = opt.iget("value", 0);

    std::vector<int> a(n, value);

    d.line(n);
    d.line(a);
}

int main() {
    problem("sample", _std);
    std_config(PT_STD, execname("std"));

    add_gen("random", gen_random);
    add_gen("hack", gen_hack);

    testconfig c(_config);
    each_eval_with(c, _in, _ans);
}
```

在具名生成器模式中，`each_eval_with(c, _in, _ans)` 会先读取生成器名称，然后由对应生成器继续读取本组配置后面的字段。

例如这一行：

```text
random n=100,max=100000,sorted
```

`each_eval_with` 会先读取：

```text
random
```

然后 `gen_random` 中的：

```cpp
c.get(opt);
```

会把下一个 token 读作 `options`：

```text
n=100,max=100000,sorted
```

常用方法：

```cpp
std::string get(const std::string& key, const std::string& fallback = "no") const;
std::string get(ll key, const std::string& fallback = "no") const;

int iget(const std::string& key, int fallback = 0) const;
int iget(ll key, int fallback = 0) const;

ll llget(const std::string& key, ll fallback = 0) const;
ll llget(ll key, ll fallback = 0) const;

bool bget(const std::string& key) const;
bool bget(ll key) const;
```

`get` 返回字符串，`iget` 解析为 `int`，`llget` 解析为 `long long`。

`bget` 要求对应值必须是 `yes` 或 `no`。

```cpp
bool sorted = opt.bget("sorted");
```

它支持：

```text
sorted
sorted=yes
```

如果 key 不存在，会返回 false，因为 `get` 的默认 fallback 是 `"no"`。

如果要显式关闭某个 flag，可以写：

```text
sorted=no
```

`options` 也支持数字 key，数字会通过 `to_string` 转成字符串后查询。

```text
1=100,2=200,3=300
```

```cpp
int a = opt.iget(1);
int b = opt.iget(2);
int c = opt.iget(3);
```

`options` 适合小规模的单组参数开关。如果一组数据有很多结构化参数，建议直接使用普通的 `c.get(...)` 逐项读取。
