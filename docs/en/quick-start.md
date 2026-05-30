# Quick start

This page shows the common standard workflow and how to select different generators from the config file.

## A minimal standard-workflow problem

A minimal directory may look like this:

```text
source/aplusb/
  gen.cpp
  std.cpp
  aplusb.config
```

Example `aplusb.config`:

```text
Config
3
1 10
1 100
1 1000000000
```

The first token must be `Config`. The next integer is usually the number of test cases. The remaining content is read by your generator.

Example `std.cpp`:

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

Example `gen.cpp`:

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

    // Use the default executable name:
    //   Windows: .\aplusb.exe
    //   Unix-like: ./aplusb
    // Or explicitly configure it:
    std_config(PT_STD, execname("std"));

    testconfig c(_config);
    each_eval_with(c, _in, _ans, gen_case);
}
```

This will generate:

```text
aplusb1.in
aplusb1.ans
aplusb2.in
aplusb2.ans
aplusb3.in
aplusb3.ans
```

The public build/install scripts place final data under:

```text
data/aplusb/
```
## Standard workflow with named generators

When a config file needs to choose different generator functions for different cases, register them with `add_gen`.

Example config:

```text
Config
4
small 1 10
small 1 100
large 1 1000000000
hack  0 0
```

Example generator:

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

Here `each_eval_with(c, _in, _ans)` reads the generator name for every case and dispatches to the corresponding function.
