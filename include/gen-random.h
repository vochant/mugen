#pragma once

#include "gen-base.h"

#include <algorithm>
#include <random>
#include <chrono>

// High quality random source
inline std::mt19937_64 rnd((std::random_device {})());

inline void gen_seed(u64 s) { rnd.seed(s); }
inline void gen_seed_time() { rnd.seed(std::chrono::steady_clock().now().time_since_epoch().count()); }
inline void gen_seed_device() { rnd.seed(std::random_device{}()); }
template<typename T> inline void gen_seed_hash(const T& x) { rnd.seed(std::hash<T>{}(x)); }

// High quality random integer generator
template<typename T> inline T randInt(T a, T b) {
    if (a > b) std::swap(a, b);
    return std::uniform_int_distribution<T>(a, b)(rnd);
}

// High quality random real number generator
template<typename T> inline T randReal(T a, T b) {
    if (a > b) std::swap(a, b);
    return std::uniform_real_distribution<T>(a, b)(rnd);
}

// std::shuffle wrapper
template<typename T1, typename T2> inline void gen_shuffle(T1 a, T2 b) { std::shuffle(a, b, rnd); }