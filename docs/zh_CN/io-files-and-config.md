# IO、文件名和配置

本页介绍 `testdata`、`testreader`、`testconfig`，以及默认文件名和 config 迭代辅助。`options` 单独放在下一页。

## `testdata`

`testdata` 用于向文件写出生成数据。

```cpp
testdata d("sample.in");
d.put(1, 2, 3, _line);
d.line(4, 5);
d.line(std::vector<int>{1, 2, 3});
```

常用方法：

```cpp
testdata(const std::string& name);

testdata& put(value);
testdata& put(args...);
testdata& put(std::vector<T>);
testdata& put(std::pair<T, U>);
testdata& put(std::tuple<T...>);

testdata& line();
testdata& line(args...);
testdata& attr(value);
testdata& prec(int n);

testdata& lf(bool enabled = true);
testdata& crlf(bool enabled = true);

const std::string& name() const;
std::fstream& raw();
void close();
```

`put` 会以空格分隔写入值。`line` 会结束当前行。`attr` 会直接写入底层流，不额外插入前导空格。

在未定义 `GEN_NO_INT128` 时，`testdata` 支持写出 `i128` 和 `u128`。
## `testreader`

`testreader` 用于从文件读取值。

```cpp
testreader r("sample.in");

int n;
long long x;
r.get(n, x);
```

常用方法：

```cpp
testreader(const std::string& name);

testreader& get(value);
testreader& get(args...);

bool eof() const;
const std::string& name() const;
std::fstream& raw();
void close();
```

在未定义 `GEN_NO_INT128` 时，`testreader` 支持读取 `i128` 和 `u128`。
## `testconfig`

`testconfig` 是用于 config 文件的 `testreader`。它要求第一个 token 为：

```text
Config
```

示例：

```cpp
testconfig c(_config);
```

这会打开：

```text
problemName + ".config"
```

常用方法：

```cpp
testconfig(const std::string& name);
testconfig(_config_t);

testconfig& get(value);
testconfig& get(args...);
```

它也支持读取 `options`。
## 文件名辅助函数

在调用：

```cpp
problem("aplusb");
```

之后，这些辅助函数会产生默认文件名：

```cpp
_in(1)   // aplusb1.in
_out(1)  // aplusb1.out
_ans(1)  // aplusb1.ans
_suf("foo")(1) // aplusb1.foo
```
## Config 迭代和多测辅助

```cpp
eachconfig(c, func);
```

从 config 中读取测试点数量，并对每个测试点调用：

```cpp
func(c, caseId);
```

```cpp
multitest(T, d, func);
```

写入 `T`，然后对每个子测试调用：

```cpp
func(d, testId);
```

```cpp
multitest(c, d, func);
```

从 config 中读取 `T`，写入数据文件，然后对每个子测试调用：

```cpp
func(c, d, testId);
```
