# 随机 API

随机模块由 `gen-random.h` 提供，用于设置 seed、生成随机数和打乱容器。

随机模块由以下头文件提供：

```cpp
#include "gen-random.h"
```
它提供全局随机引擎和若干生成器常用辅助函数。

常见用途包括：

- 设置随机种子；
- 生成随机整数；
- 生成随机实数；
- 打乱容器。

### 设置随机种子

mugen 提供了几种 seed 辅助函数。

```cpp
gen_seed(12345);
```

使用固定种子，适合需要可复现数据时使用。

```cpp
gen_seed_time();
```

使用当前时间作为种子。

```cpp
gen_seed_device();
```

使用 `std::random_device` 作为种子。

```cpp
gen_seed_hash("sample-1");
```

使用单个输入值的 `std::hash` 作为种子。

`gen_seed_hash` 只接受单个输入。如果希望多个值共同影响 seed，需要先把它们组合起来：

```cpp
gen_seed_hash("sample:" + std::to_string(id));
```

或者：

```cpp
std::string seed = "random-array:n=" + std::to_string(n) + ":max=" + std::to_string(maxv);
gen_seed_hash(seed);
```

示例：

```cpp
#include "gen-random.h"

int main() {
    gen_seed(20260527);

    int x = randInt(1, 100);
    double y = randReal(0.0, 1.0);
}
```

常见写法是用题目名和测试点编号组成一个字符串种子：

```cpp
void gen_case(testconfig& c, testdata& d, int id) {
    gen_seed_hash("sample:" + std::to_string(id));

    int n = randInt(1, 100);
    d.line(n);
}
```

正式数据生成通常建议使用固定种子或 hash 产生的可复现种子。`gen_seed_time()` 和 `gen_seed_device()` 更适合本地临时实验。

### `randInt`

```cpp
randInt(l, r)
```

返回闭区间 `[l, r]` 内的均匀随机整数。

示例：

```cpp
int x = randInt(1, 100);
long long y = randInt(1LL, 1000000000000LL);
```

`randInt` 是一个模板，因此可以用于不同整数类型。如果 `l > r`，它会自动交换两个端点。

```cpp
int x = randInt(100, 1); // 等价于 randInt(1, 100)
```

示例：

```cpp
void gen_case(testconfig& c, testdata& d) {
    int n = randInt(1, 100000);
    int m = randInt(0, n);

    d.line(n, m);
}
```

### `randReal`

```cpp
randReal(l, r)
```

返回由底层实数分布生成的随机实数，通常可用于生成 `l` 到 `r` 之间的值。

示例：

```cpp
double x = randReal(0.0, 1.0);
double y = randReal(-100.0, 100.0);
```

它常用于几何或概率类生成器。

```cpp
void gen_points(testconfig& c, testdata& d) {
    int n;
    c.get(n);

    d.line(n);
    d.prec(10);
    for (int i = 1; i <= n; i++) {
        double x = randReal(-1e6, 1e6);
        double y = randReal(-1e6, 1e6);
        d.line(x, y);
    }
}
```

### `gen_shuffle`

```cpp
gen_shuffle(begin, end)
```

使用 mugen 的全局随机引擎打乱一个容器。

示例：生成随机排列。

```cpp
void gen_perm(testconfig& c, testdata& d) {
    int n;
    c.get(n);

    std::vector<int> p(n);
    iota(p.begin(), p.end(), 1);

    gen_shuffle(p.begin(), p.end());

    d.line(n);
    d.line(p);
}
```

示例：生成并打乱树边。

```cpp
void gen_tree(testconfig& c, testdata& d) {
    int n;
    c.get(n);

    std::vector<std::pair<int, int>> edges;
    for (int i = 2; i <= n; i++) {
        int fa = randInt(1, i - 1);
        edges.push_back({fa, i});
    }

    gen_shuffle(edges.begin(), edges.end());

    d.line(n);
    for (auto [u, v] : edges) {
        d.line(u, v);
    }
}
```

### 综合示例

配置文件示例：

```text
Config
3
random n=10,max=100,shuffle
random n=100,max=100000,seed=large
real n=20,l=-1,r=1
```

生成器示例：

```cpp
#include "gen-control.h"
#include "gen-random.h"
#include "gen-util.h"

void gen_random(testconfig& c, testdata& d) {
    options opt;
    c.get(opt);

    int n = opt.iget("n", 10);
    int maxv = opt.iget("std::max", 100);
    std::string seed = opt.get("seed", "default");

    std::string hash_seed = "random-array:n=" + std::to_string(n)
                     + ":max=" + std::to_string(maxv)
                     + ":seed=" + seed;

    gen_seed_hash(hash_seed);

    std::vector<int> a = gen_vec<int>(n, [&](int) {
        return randInt(1, maxv);
    });

    if (opt.bget("shuffle")) {
        gen_shuffle(a.begin(), a.end());
    }

    d.line(n);
    d.line(a);
}

void gen_real(testconfig& c, testdata& d) {
    options opt;
    c.get(opt);

    int n = opt.iget("n", 10);
    double l = stod(opt.get("l", "0"));
    double r = stod(opt.get("r", "1"));

    gen_seed_hash("real:n=" + std::to_string(n) + ":l=" + opt.get("l", "0") + ":r=" + opt.get("r", "1"));

    d.line(n);
    d.prec(12);
    for (int i = 1; i <= n; i++) {
        d.line(randReal(l, r));
    }
}

int main() {
    problem("sample", _std);
    std_config(PT_STD, execname("std"));

    add_gen("random", gen_random);
    add_gen("real", gen_real);

    testconfig c(_config);
    each_eval_with(c, _in, _ans);
}
```
