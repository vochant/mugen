# Vector utilities

This page lists vector creation, transformation, aggregation, sorting, ranking, sampling, and grouping helpers from `gen-util.h`.

mugen exposes a header-only set of vector utilities in the `gvec` namespace (header: `include/gen-vector.h`). The following subsections group the helpers by purpose and list the public functions with short descriptions, so generator authors can use this chapter as an API reference.

### Creation

- `make<T>(size_t n, F&& func)` — create `std::vector<T>` by calling `func(i)` for `i=0..n-1`.
- `fill<T>(size_t n, F&& func)` — create `std::vector<T>` by calling `func()` `n` times.
- `iter<T>(size_t n, const T& init, F&& func)` — iterative generator: first `init`, then `current = func(current)`.
- `unfold<T>(const T& init, F&& func)` — repeatedly apply `func(current)` which returns `std::optional<T>` until empty.
- `ex_iter<N>(size_t n, F&& func, Ts... inits)` — extended N-step iterator using last N values.
- `ex_unfold<N>(F&& func, Ts... inits)` — extended N-step unfold, `func` returns `std::optional<T>`.
- `range<T>(T n)` / `range<T>(T l, T r, S step=1)` — integer range generators.

### Transform & combine

- `map(const std::vector<T>& vec, F&& func)` — map each element.
- `flat_map(const std::vector<T>& vec, F&& func)` — map to vectors and flatten.
- `map_if(const std::vector<T>& vec, F1&& pred, F2&& mapper)` — conditional map.
- `filter(const std::vector<T>& vec, F&& pred)` — keep elements matching `pred`.
- `filter_map(const std::vector<T>& vec, F1&& pred, F2&& mapper)` — filter then map.
- `concat(const std::vector<T>& a, const std::vector<Ts>&... rest)` — concatenate vectors.
- `zip(const std::vector<Ts>&... vecs)` — zip multiple vectors to pairs/tuples (special-cased for 2 => `pair`).
- `zip_with(F&& func, const std::vector<Ts>&... vecs)` — combine with function.
- `unzip(const std::vector<std::pair<T1,T2>>& vec)` / `unzip(const std::vector<std::tuple<...>>& vec)` — split pairs/tuples.

### Slicing & windows

- `slice(const std::vector<T>& vec, size_t L, size_t R)` — half-open `[L,R)` slice.
- `take(const std::vector<T>& vec, size_t count)` / `skip(const std::vector<T>& vec, size_t count)` — first/remaining elements.
- `take_while`, `skip_while` — take/skip while predicate holds.
- `window(const std::vector<T>& vec, size_t k)` — sliding windows of size `k`.
- `adj(const std::vector<T>& vec)` — adjacent pairs.

### Aggregation & scans

- `foldl`, `foldr` — left/right fold with accumulator.
- `scanl`, `scanr` — prefix/suffix scans producing vectors of accumulators.
- `redl`, `redr` — reduce using elements as accumulator (requires non-empty).
- `presum<TC=void>(const std::vector<T>&)` / `sufsum<TC=void>` — prefix/suffix sums (type-castable).
- `diff`, `rdiff` — discrete difference and reverse difference.

### Sorting, ordering & deduplication

- `sort`, `ssort` — sort / stable sort returning a new vector.
- `as_sort`, `as_ssort` — in-place sort / stable sort.
- `esort`, `essort` — index-value pairs sorted by value (stable variant exists).
- `uniq`, `suniq`, `ssuniq` — remove duplicates (variants differ in sort-stability and whether sorting performed).
- `as_uniq`, `as_suniq`, `as_ssuniq` — in-place dedup variants.

### Discretization & ranking

- `disc`, `discs`, `discu`, `discr` — discrete ranking / ranking with stable sort / unique ranks / dense ranks.
- `edisc`, `ediscs`, `ediscu`, `ediscr` — same as above but returning `(index, value)` pairs.

### Sampling & randomness

- `shuffle` / `as_shuffle` — random shuffle (uses `gen_shuffle`).
- `sample(std::vector<T> vec, size_t k)` / `as_sample` — uniform sample of `k` elements.
- `choice(const std::vector<T>& vec)` — return random element.

### Indexing & extremal helpers

- `amin`, `amax`, `ramin`, `ramax` — index of min/max (forward/backward scan).
- `emin`, `emax`, `remin`, `remax` — references to min/max elements.
- `aminmax`, `eminmax`, `raminmax`, `reminmax` — pairs of (min,max) indices or references.

### Permutation & selection

- `select(const std::vector<T>& vec, const std::vector<T1>& idx)` — select by indices.
- `rmat(const std::vector<T>& vec, const std::vector<T1>& idx)` — remove indices from vector.
- `perm` / `iperm` — apply permutation or inverse permutation (safe for non-default-constructible types).

### Rotations

- `rotl`, `rotr` — return rotated copy.
- `as_rotl`, `as_rotr` — rotate in place.

### Grouping, frequency & runs

- `group_by(const std::vector<T>& vec, F&& keyfn)` — map from key to vector of items.
- `tally(const std::vector<T>& vec)` — map of counts per key.
- `freq(const std::vector<T>& vec)` — vector of `(value,count)` sorted by frequency desc.
- `mode(const std::vector<T>& vec)` — most frequent `(value,count)`.
- `rle(const std::vector<T>& vec)` / `irle` — run-length encode / decode.

### Cartesian products

- `cart`, `cart2` — full Cartesian product as flat vector or 2D rows.
- `cart_with`, `cart2_with` — product with mapping function.

### Splitting & searching

- `split_when`, `split_by`, `esplit_when`, `esplit_by` — split into sub-vectors by predicate or separator.
- `find_if`, `find`, `count_if`, `count`, `contains` — searching and counting helpers.
- `ppoint` — predicate partition point (binary search style): returns smallest index `i` such that `!pred(vec[i])`.

### Misc utilities

- `enumerate` — pair each element with its index.
- `chunk` — split into fixed-size chunks.
- `flat` — flatten 2D vector.
- `premin`, `premax`, `sufmin`, `sufmax` and their `as_` variants — prefix/suffix minima/maxima.

### Usage notes

- All helpers are header-only and templatized; include `include/gen-vector.h` and use `using namespace gvec;` in generator code.
- Where a function has both value-returning and `as_` in-place variant, prefer `as_` when you can mutate the input to avoid copies.
- Many algorithms accept a comparator `Cmp = std::less<void>` or a callable predicate; types must satisfy the usual C++ concepts indicated by templates.

For complete signatures and implementation details, see `include/gen-vector.h`.
