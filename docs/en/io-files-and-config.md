# IO, file names, and config

This page covers `testdata`, `testreader`, `testconfig`, default file-name helpers, and config iteration. `options` is documented separately.

## `testdata`

`testdata` writes generated data to a file.

```cpp
testdata d("sample.in");
d.put(1, 2, 3, _line);
d.line(4, 5);
d.line(std::vector<int>{1, 2, 3});
```

Common methods:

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

`put` writes values separated by spaces. `line` ends the current line. `attr` writes directly to the file stream without inserting a leading space.

`testdata` supports writing `i128` and `u128` when `GEN_NO_INT128` is not defined.
## `testreader`

`testreader` reads values from a file.

```cpp
testreader r("sample.in");

int n;
long long x;
r.get(n, x);
```

Common methods:

```cpp
testreader(const std::string& name);

testreader& get(value);
testreader& get(args...);

bool eof() const;
const std::string& name() const;
std::fstream& raw();
void close();
```

`testreader` also supports reading `i128` and `u128` when `GEN_NO_INT128` is not defined.
## `testconfig`

`testconfig` is a `testreader` for config files. It requires the first token to be:

```text
Config
```

Example:

```cpp
testconfig c(_config);
```

This opens:

```text
problemName + ".config"
```

Common methods:

```cpp
testconfig(const std::string& name);
testconfig(_config_t);

testconfig& get(value);
testconfig& get(args...);
```

It also supports reading `options`.
## File-name helpers

After:

```cpp
problem("aplusb");
```

these helpers produce default file names:

```cpp
_in(1)   // aplusb1.in
_out(1)  // aplusb1.out
_ans(1)  // aplusb1.ans
_suf("foo")(1) // aplusb1.foo
```
## Config iteration helpers

```cpp
eachconfig(c, func);
```

Reads the number of cases from config and calls:

```cpp
func(c, caseId);
```

for every case.

```cpp
multitest(T, d, func);
```

Writes `T`, then calls:

```cpp
func(d, testId);
```

for every subtest.

```cpp
multitest(c, d, func);
```

Reads `T` from config, writes it to data, then calls:

```cpp
func(c, d, testId);
```

for every subtest.
