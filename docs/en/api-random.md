# Random API

The random module is provided by `gen-random.h` and covers seeding, random numbers, and shuffling.

The random module is provided by:

```cpp
#include "gen-random.h"
```
It provides a global random engine and several helper functions for generator code.

Common uses include:

- setting the random seed,
- generating random integers,
- generating random real numbers,
- shuffling containers.

### Seeding

mugen provides several seed helpers.

```cpp
gen_seed(12345);
```

Use a fixed seed when you want reproducible data.

```cpp
gen_seed_time();
```

Use the current time as seed.

```cpp
gen_seed_device();
```

Use `std::random_device` as seed.

```cpp
gen_seed_hash("sample-1");
```

Use `std::hash` of one input value as seed.

`gen_seed_hash` accepts a single input. If several values should affect the seed, combine them first:

```cpp
gen_seed_hash("sample:" + std::to_string(id));
```

or:

```cpp
std::string seed = "random-array:n=" + std::to_string(n) + ":max=" + std::to_string(maxv);
gen_seed_hash(seed);
```

Example:

```cpp
#include "gen-random.h"

int main() {
    gen_seed(20260527);

    int x = randInt(1, 100);
    double y = randReal(0.0, 1.0);
}
```

A common pattern is to seed by problem name and case id:

```cpp
void gen_case(testconfig& c, testdata& d, int id) {
    gen_seed_hash("sample:" + std::to_string(id));

    int n = randInt(1, 100);
    d.line(n);
}
```

For official data generation, fixed seeds or hash-based reproducible seeds are usually preferred. `gen_seed_time()` and `gen_seed_device()` are more suitable for temporary local experiments.

### `randInt`

```cpp
randInt(l, r)
```

returns a uniformly distributed integer in the closed interval `[l, r]`.

Examples:

```cpp
int x = randInt(1, 100);
long long y = randInt(1LL, 1000000000000LL);
```

`randInt` is a template, so it can be used with different integer types. If `l > r`, it automatically swaps the two endpoints.

```cpp
int x = randInt(100, 1); // same as randInt(1, 100)
```

Example:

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

returns a random real number in the range produced by the underlying real distribution, usually suitable for values between `l` and `r`.

Examples:

```cpp
double x = randReal(0.0, 1.0);
double y = randReal(-100.0, 100.0);
```

It is commonly used for geometry or probability-style generators.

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

shuffles a container with mugen's global random engine.

Example: generate a random permutation.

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

Example: generate shuffled tree edges.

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

### Combined example

Example config:

```text
Config
3
random n=10,max=100,shuffle
random n=100,max=100000,seed=large
real n=20,l=-1,r=1
```

Example generator:

```cpp
#include "gen-control.h"
#include "gen-random.h"
#include "gen-util.h"

void gen_random(testconfig& c, testdata& d) {
    options opt;
    c.get(opt);

    int n = opt.iget("n", 10);
    int maxv = opt.iget("max", 100);
    std::string seed = opt.get("seed", "default");

    std::string hash_seed = "random-array:n=" + std::to_string(n)
                     + ":max=" + std::to_string(maxv)
                     + ":seed=" + seed;

    gen_seed_hash(hash_seed);

    std::vector<int> a = gen_vec<int>(n, [&]() {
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
