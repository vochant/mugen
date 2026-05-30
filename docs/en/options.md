# options

`options` packs several small parameters into one config token, which is useful for short per-case generator switches.

`options` is a compact parser for one comma-separated option token.

It is useful when a generator needs several small switches or parameters, but you still want each test case to occupy a short line in the config file.

An `options` value is read as **one token** from the config file. Spaces split config tokens, so all options for one `options` object must be written without spaces.

Example config:

```text
Config
4
random n=10,max=100
random n=100,max=100000,sorted
random n=1000,max=1000000000,distinct=yes
hack type=same,n=20,value=7
```
The option token format is:

```text
key=value,key=value,flag
```

A token without `=` is treated as:

```text
flag=yes
```

So these two forms are equivalent:

```text
sorted
sorted=yes
```

Example:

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

In named-generator mode, `each_eval_with(c, _in, _ans)` first reads the generator name. Then the selected generator continues reading the remaining config fields.

For example, in this line:

```text
random n=100,max=100000,sorted
```

`each_eval_with` reads:

```text
random
```

and `gen_random` reads the next token as an `options` object:

```text
n=100,max=100000,sorted
```

Common methods:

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

`get` returns a string. `iget` parses an `int`. `llget` parses a `long long`.

`bget` expects the stored value to be either `yes` or `no`.

```cpp
bool sorted = opt.bget("sorted");
```

This works for:

```text
sorted
sorted=yes
```

and returns false when the key is missing, because the default fallback of `get` is `"no"`.

To explicitly disable a flag, write:

```text
sorted=no
```

Numeric keys are also supported. They are converted with `to_string`.

```text
1=100,2=200,3=300
```

```cpp
int a = opt.iget(1);
int b = opt.iget(2);
int c = opt.iget(3);
```

`options` is best for small per-case switches. If the case has many structured parameters, prefer ordinary `c.get(...)` fields.
