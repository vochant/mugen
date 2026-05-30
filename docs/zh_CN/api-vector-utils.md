# 向量工具

本页列出 `gen-util.h` 中常用的向量创建、变换、聚合、排序、离散化、抽样和分组工具。

## 向量工具函数

mugen 在 `gvec` 命名空间中提供一组头文件级向量工具（头文件：`include/gen-vector.h`）。下列子节按用途归类这些辅助函数，并给出简要说明，可作为生成器作者的 API 参考。

### 创建类函数

- `make<T>(size_t n, F&& func)` — 通过 `func(i)` 生成长度为 `n` 的 `std::vector<T>`。
- `fill<T>(size_t n, F&& func)` — 调用 `func()` `n` 次生成向量。
- `iter<T>(size_t n, const T& init, F&& func)` — 迭代生成：先 `init`，随后 `current = func(current)`。
- `unfold<T>(const T& init, F&& func)` — `func` 返回 `std::optional<T>`，直至返回空停止。
- `ex_iter<N>(size_t n, F&& func, Ts... inits)` — 基于最近 N 项的扩展迭代器。
- `ex_unfold<N>(F&& func, Ts... inits)` — 扩展 N 步展开，`func` 返回 `std::optional<T>`。
- `range<T>(T n)` / `range<T>(T l, T r, S step=1)` — 整数区间生成器。

### 变换与合并

- `map(const std::vector<T>& vec, F&& func)` — 映射每个元素。
- `flat_map(const std::vector<T>& vec, F&& func)` — 映射为向量并扁平化。
- `map_if(const std::vector<T>& vec, F1&& pred, F2&& mapper)` — 条件映射。
- `filter(const std::vector<T>& vec, F&& pred)` — 过滤满足谓词的元素。
- `filter_map(const std::vector<T>& vec, F1&& pred, F2&& mapper)` — 先过滤再映射。
- `concat(const std::vector<T>& a, const std::vector<Ts>&... rest)` — 连接多个向量。
- `zip(const std::vector<Ts>&... vecs)` — 将多个向量压缩为 pair/tuple（2 个向量特殊返回 `pair`）。
- `zip_with(F&& func, const std::vector<Ts>&... vecs)` — 使用函数合并多个向量。
- `unzip(const std::vector<std::pair<T1,T2>>& vec)` / `unzip(const std::vector<std::tuple<...>>& vec)` — 拆分 pair/tuple。

### 切片与滑窗

- `slice(const std::vector<T>& vec, size_t L, size_t R)` — 半开区间 `[L,R)` 的切片。
- `take(const std::vector<T>& vec, size_t count)` / `skip(const std::vector<T>& vec, size_t count)` — 取前若干/跳过若干元素。
- `take_while`, `skip_while` — 在谓词为真时取/跳过。
- `window(const std::vector<T>& vec, size_t k)` — 滑动窗口，窗口大小为 `k`。
- `adj(const std::vector<T>& vec)` — 相邻元素对。

### 聚合与扫描

- `foldl`, `foldr` — 左/右折叠累积。
- `scanl`, `scanr` — 前缀/后缀扫描，返回累积结果向量。
- `redl`, `redr` — 使用元素自身作为累积（要求非空）。
- `presum<TC=void>(const std::vector<T>&)` / `sufsum<TC=void>` — 前缀/后缀和（可指定返回类型）。
- `diff`, `rdiff` — 一阶差分与反向差分。

### 排序与去重

- `sort`, `ssort` — 返回新排序向量（普通/稳定）。
- `as_sort`, `as_ssort` — 就地排序（普通/稳定）。
- `esort`, `essort` — 返回按值排序的索引-值对（存在稳定变体）。
- `uniq`, `suniq`, `ssuniq` — 去重（区别在于是否排序及排序稳定性）。
- `as_uniq`, `as_suniq`, `as_ssuniq` — 就地去重。

### 离散化与排名

- `disc`, `discs`, `discu`, `discr` — 离散化/排名/稠密排名等变体。
- `edisc`, `ediscs`, `ediscu`, `ediscr` — 返回 `(index, value)` 的对应变体。

### 采样与随机

- `shuffle` / `as_shuffle` — 随机打乱（使用 `gen_shuffle`）。
- `sample(std::vector<T> vec, size_t k)` / `as_sample` — 随机抽样 `k` 个元素。
- `choice(const std::vector<T>& vec)` — 随机取一个元素。

### 索引与极值

- `amin`, `amax`, `ramin`, `ramax` — 最小/最大值的下标（正向/反向扫描）。
- `emin`, `emax`, `remin`, `remax` — 返回最小/最大元素的引用。
- `aminmax`, `eminmax`, `raminmax`, `reminmax` — 同时返回最小和最大（下标或引用）。

### 排列与选取

- `select(const std::vector<T>& vec, const std::vector<T1>& idx)` — 按索引选取元素。
- `rmat(const std::vector<T>& vec, const std::vector<T1>& idx)` — 从向量中删除指定索引。
- `perm` / `iperm` — 应用置换或求逆置换（兼容不可默认构造类型）。

### 旋转操作

- `rotl`, `rotr` — 返回旋转后的拷贝。
- `as_rotl`, `as_rotr` — 就地旋转。

### 分组、频率与运行长度

- `group_by(const std::vector<T>& vec, F&& keyfn)` — 按键分组，返回 `map<Key, vector<T>>`。
- `tally(const std::vector<T>& vec)` — 计数表（map）。
- `freq(const std::vector<T>& vec)` — 按频率降序的 `(value,count)` 向量。
- `mode(const std::vector<T>& vec)` — 出现频率最高的 `(value,count)`。
- `rle(const std::vector<T>& vec)` / `irle` — 运行长度编码/解码。

### 笛卡尔积

- `cart`, `cart2` — 笛卡尔积，平铺或按行组织。
- `cart_with`, `cart2_with` — 带映射函数的笛卡尔积。

### 拆分与查找

- `split_when`, `split_by`, `esplit_when`, `esplit_by` — 按谓词或分隔符拆分为子向量。
- `find_if`, `find`, `count_if`, `count`, `contains` — 查找/计数辅助函数。
- `ppoint` — 谓词分界点（二分样式）：返回最小下标 `i` 使 `!pred(vec[i])`。

### 其它工具

- `enumerate` — 为每个元素配上索引。
- `chunk` — 按固定大小拆分为块。
- `flat` — 扁平化二维向量。
- `premin`, `premax`, `sufmin`, `sufmax` 及其 `as_` 变体 — 前缀/后缀最小/最大值。

### 使用说明

- 所有函数为头文件实现并模板化；在生成器代码中包含 `include/gen-vector.h` 并 `using namespace gvec;`。
- 对于同时提供返回新对象和值就地修改的函数，若可变更输入优先使用 `as_` 系列以避免拷贝。
- 许多算法接受比较器 `Cmp = std::less<void>` 或谓词，可按常规 C++ 要求传入类型与可调用对象。

完整签名与实现细节请参阅 `include/gen-vector.h`。

这些函数主要面向生成器代码，可以与工作流层分开包含。
