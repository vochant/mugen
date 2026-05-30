#pragma once

#include "gen-base.h"
#include "gen-random.h"
#include "gen-logger.h"

#include <vector>
#include <functional>
#include <utility>
#include <tuple>
#include <algorithm>
#include <type_traits>
#include <iterator>
#include <cassert>
#include <optional>
#include <map>
#include <numeric>
#include <limits>

namespace gvec {
    namespace detail {
        template<size_t N, typename F, typename T, size_t... Is>
        inline auto invoke_last(const std::vector<T>& vec, F&& func, std::index_sequence<Is...>) {
            return func(vec[vec.size() - N + Is]...);
        }

        template<typename T>
        struct is_vector : std::false_type {};

        template<typename T, typename Alloc>
        struct is_vector<std::vector<T, Alloc>> : std::true_type {};

        template<typename T>
        inline constexpr bool is_vector_v = is_vector<T>::value;

        template<typename Tuple, size_t... Is>
        inline auto make_tuple_vectors_impl(std::index_sequence<Is...>) {
            return std::tuple<std::vector<std::tuple_element_t<Is, Tuple>>...>{};
        }

        template<typename Tuple>
        inline auto make_tuple_vectors() {
            return make_tuple_vectors_impl<Tuple>(
                std::make_index_sequence<std::tuple_size_v<Tuple>>{}
            );
        }

        template<typename Tuple, typename Res, size_t... Is>
        inline void unzip_tuple_push(Res& res, const Tuple& t, std::index_sequence<Is...>) {
            (std::get<Is>(res).push_back(std::get<Is>(t)), ...);
        }

        template<typename Res, size_t... Is>
        inline void unzip_tuple_reserve(Res& res, size_t n, std::index_sequence<Is...>) {
            (std::get<Is>(res).reserve(n), ...);
        }
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T, F, size_t>>
    >
    inline std::vector<T> make(size_t n, F&& func) {
        std::vector<T> res;
        res.reserve(n);
        for (size_t i = 0; i < n; i++) res.push_back(func(i));
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T, F>>
    >
    inline std::vector<T> fill(size_t n, F&& func) {
        std::vector<T> res;
        res.reserve(n);
        for (size_t i = 0; i < n; i++) res.push_back(func());
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T, F, T>>
    >
    inline std::vector<T> iter(size_t n, const T& init, F&& func) {
        if (n == 0) return {};
        std::vector<T> res;
        res.reserve(n);
        T current = init;
        res.push_back(current);
        for (size_t i = 1; i < n; i++) {
            current = func(current);
            res.push_back(current);
        }
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<std::optional<T>, F, T>>
    >
    inline std::vector<T> unfold(const T& init, F&& func) {
        std::vector<T> res;
        T current = init;
        res.push_back(current);
        while (true) {
            auto nx = func(current);
            if (!nx.has_value()) break;
            current = std::move(nx.value());
            res.push_back(current);
        }
        return res;
    }

    template<
        size_t N,
        typename F, 
        typename... Ts,
        typename = std::enable_if_t<(sizeof...(Ts) > 0)> 
    >
    inline auto ex_iter(size_t n, F&& func, Ts... inits) {
        static_assert(sizeof...(inits) >= N);
        using T = std::common_type_t<Ts...>;
        std::vector<T> res;
        if (n == 0) return res;
        res.reserve(n);
        (res.push_back(static_cast<T>(inits)), ...);
        if (n <= N) {
            res.resize(n);
            return res;
        }
        for (size_t i = N; i < n; ++i) {
            auto next_val = detail::invoke_last<N>(
                res, 
                func, 
                std::make_index_sequence<N>{}
            );
            res.push_back(next_val);
        }
        return res;
    }

    template<
        size_t N,
        typename F, 
        typename... Ts,
        typename = std::enable_if_t<(sizeof...(Ts) > 0)>
    >
    inline auto ex_unfold(F&& func, Ts... inits) {
        static_assert(sizeof...(inits) >= N);
        using T = std::common_type_t<Ts...>;
        std::vector<T> res;
        (res.push_back(static_cast<T>(inits)), ...);
        while (true) {
            auto next_val = detail::invoke_last<N>(
                res, 
                func, 
                std::make_index_sequence<N>{}
            );
            if (!next_val.has_value()) break;
            res.push_back(next_val.value());
        }
        return res;
    }

    template<
        typename... Ts,
        typename = std::enable_if_t<(sizeof...(Ts) >= 2)>
    >
    inline auto zip(const std::vector<Ts>&... vecs) {
        std::size_t min_size = std::min({vecs.size()...});
        using TT = std::tuple<Ts...>;
        if constexpr (sizeof...(Ts) == 2) {
            using T1 = std::tuple_element_t<0, TT>;
            using T2 = std::tuple_element_t<1, TT>;
            std::vector<std::pair<T1, T2>> result;
            result.reserve(min_size);
            for (std::size_t i = 0; i < min_size; ++i) result.emplace_back(vecs[i]...);
            return result;
        }
        else {
            std::vector<TT> result;
            result.reserve(min_size);
            for (std::size_t i = 0; i < min_size; ++i) result.emplace_back(vecs[i]...);
            return result;
        }
    }

    template<
        typename F,
        typename... Ts,
        typename = std::enable_if_t<
            (sizeof...(Ts) >= 2) && 
            std::is_invocable_v<F, Ts...>
        >
    >
    inline auto zip_with(F&& func, const std::vector<Ts>&... vecs) {
        using T1 = std::invoke_result_t<F, Ts...>;
        std::size_t min_size = std::min({vecs.size()...});
        std::vector<T1> res;
        res.reserve(min_size);
        for (std::size_t i = 0; i < min_size; ++i) {
            res.push_back(func(vecs[i]...));
        }
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_v<F, T>>
    >
    inline auto map(const std::vector<T>& vec, F&& func) {
        using T2 = std::invoke_result_t<F, T>;
        std::vector<T2> res;
        res.reserve(vec.size());
        for (const auto& i : vec) res.push_back(func(i));
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline std::vector<T> filter(const std::vector<T>& vec, F&& func) {
        std::vector<T> res;
        res.reserve(vec.size());
        for (const auto& i : vec) {
            if (func(i)) res.push_back(i);
        }
        return res;
    }

    template<typename T>
    inline std::vector<T> rev(const std::vector<T>& vec) {
        if (vec.empty()) return {};
        std::vector<T> res;
        res.reserve(vec.size());
        for (size_t i = vec.size(); i-- > 0;) {
            res.push_back(vec[i]);
        }
        return res;
    }

    template<typename T>
    inline std::vector<T>& as_rev(std::vector<T>& vec) {
        std::reverse(vec.begin(), vec.end());
        return vec;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline bool any(const std::vector<T>& vec, F&& func) {
        for (const auto& i : vec) {
            if (func(i)) return true;
        }
        return false;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline bool all(const std::vector<T>& vec, F&& func) {
        for (const auto& i : vec) {
            if (!func(i)) return false;
        }
        return true;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline bool none(const std::vector<T>& vec, F&& func) {
        for (const auto& i : vec) {
            if (func(i)) return false;
        }
        return true;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline bool any_not(const std::vector<T>& vec, F&& func) {
        for (const auto& i : vec) {
            if (!func(i)) return true;
        }
        return false;
    }

    template<
        typename T,
        typename F1,
        typename F2,
        typename = std::enable_if_t<
            std::is_invocable_r_v<bool, F1, T> &&
            std::is_invocable_v<F2, T>
        >
    >
    inline auto filter_map(const std::vector<T>& vec, F1&& func1, F2&& func2) {
        using T2 = std::invoke_result_t<F2, T>;
        std::vector<T2> res;
        res.reserve(vec.size());
        for (const auto& i : vec) {
            if (func1(i)) res.push_back(func2(i));
        }
        return res;
    }

    template<
        typename T,
        typename F1,
        typename F2,
        typename = std::enable_if_t<
            std::is_invocable_r_v<bool, F1, T> &&
            std::is_invocable_r_v<T, F2, T>
        >
    >
    inline std::vector<T> map_if(const std::vector<T>& vec, F1&& func1, F2&& func2) {
        std::vector<T> res;
        res.reserve(vec.size());
        for (const auto& i : vec) {
            if (func1(i)) res.push_back(func2(i));
            else res.push_back(i);
        }
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<detail::is_vector_v<std::invoke_result_t<F, T>>>
    >
    inline auto flat_map(const std::vector<T>& vec, F&& func) {
        std::invoke_result_t<F, T> res;
        res.reserve(vec.size());
        for (const auto& i : vec) {
            auto tmp = func(i);
            res.insert(
                res.end(),
                std::move_iterator(tmp.begin()),
                std::move_iterator(tmp.end())
            );
        }
        return res;
    }

    template<typename T>
    inline std::vector<T> take(const std::vector<T>& vec, size_t count) {
        assert(vec.size() >= count);
        std::vector<T> res;
        res.reserve(count);
        res.insert(res.begin(), vec.begin(), vec.begin() + count);
        return res;
    }

    template<typename T>
    inline std::vector<T> skip(const std::vector<T>& vec, size_t count) {
        if (vec.size() <= count) return {};
        std::vector<T> res;
        res.reserve(vec.size() - count);
        res.insert(res.begin(), vec.begin() + count, vec.end());
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline std::vector<T> take_while(const std::vector<T>& vec, F&& func) {
        size_t count = 0;
        for (; count < vec.size() && func(vec[count]); count++);
        std::vector<T> res;
        res.reserve(count);
        res.insert(res.begin(), vec.begin(), vec.begin() + count);
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline std::vector<T> skip_while(const std::vector<T>& vec, F&& func) {
        size_t count = 0;
        for (; count < vec.size() && func(vec[count]); count++);
        std::vector<T> res;
        res.reserve(vec.size() - count);
        res.insert(res.begin(), vec.begin() + count, vec.end());
        return res;
    }

    template<
        typename T,
        typename T1,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T1, F, T1, T>>
    >
    inline T1 foldl(const std::vector<T>& vec, T1 init, F&& func) {
        for (const auto& i : vec) init = func(init, i);
        return init;
    }

    template<
        typename T,
        typename T1,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T1, F, T1, T>>
    >
    inline T1 foldr(const std::vector<T>& vec, T1 init, F&& func) {
        if (vec.empty()) return init;
        for (size_t i = vec.size(); i-- > 0;) init = func(init, vec[i]);
        return init;
    }

    template<
        typename T,
        typename T1,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T1, F, T1, T>>
    >
    inline std::vector<T1> scanl(const std::vector<T>& vec, T1 init, F&& func) {
        std::vector<T1> res;
        res.reserve(vec.size());
        for (const auto& i : vec) {
            init = func(init, i);
            res.push_back(init);
        }
        return res;
    }

    template<
        typename T,
        typename T1,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T1, F, T1, T>>
    >
    inline std::vector<T1> scanr(const std::vector<T>& vec, T1 init, F&& func) {
        if (vec.empty()) return {};
        std::vector<T1> res;
        res.reserve(vec.size());
        for (size_t i = vec.size(); i-- > 0;) {
            init = func(init, vec[i]);
            res.push_back(init);
        }
        std::reverse(res.begin(), res.end());
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T, F, T, T>>
    >
    inline T redl(const std::vector<T>& vec, F&& func) {
        assert(!vec.empty());
        T res = vec[0];
        for (size_t i = 1; i < vec.size(); i++) {
            res = func(res, vec[i]);
        }
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<T, F, T, T>>
    >
    inline T redr(const std::vector<T>& vec, F&& func) {
        assert(!vec.empty());
        T res = vec[vec.size() - 1];
        if (vec.size() == 1) return res;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            res = func(res, vec[i]);
        }
        return res;
    }

    template<typename T>
    inline std::vector<std::pair<size_t, T>> enumerate(const std::vector<T>& vec) {
        std::vector<std::pair<size_t, T>> res;
        res.reserve(vec.size());
        for (size_t i = 0; i < vec.size(); i++) res.push_back({i, vec[i]});
        return res;
    }

    template<typename T>
    inline std::vector<std::vector<T>> chunk(const std::vector<T>& vec, size_t chunk_size) {
        assert(chunk_size > 0);
        std::vector<std::vector<T>> res;
        res.reserve((vec.size() + chunk_size - 1) / chunk_size);
        for (size_t i = 0; i < vec.size(); i += chunk_size) {
            size_t end = std::min(vec.size(), i + chunk_size);
            res.emplace_back(vec.begin() + i, vec.begin() + end);
        }
        return res;
    }

    template<typename T>
    inline std::vector<T> flat(const std::vector<std::vector<T>>& vec2d) {
        std::vector<T> res;
        size_t total = 0;
        for (const auto& v : vec2d) total += v.size();
        res.reserve(total);
        for (const auto& v : vec2d) {
            res.insert(res.end(), v.begin(), v.end());
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> sort(std::vector<T> vec, Cmp cmp = Cmp{}) {
        std::sort(vec.begin(), vec.end(), cmp);
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> ssort(std::vector<T> vec, Cmp cmp = Cmp{}) {
        std::stable_sort(vec.begin(), vec.end(), cmp);
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_sort(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::sort(vec.begin(), vec.end(), cmp);
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_ssort(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::stable_sort(vec.begin(), vec.end(), cmp);
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<std::pair<size_t, T>> esort(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::vector<std::pair<size_t, T>> res;
        res.reserve(vec.size());
        for (size_t i = 0; i < vec.size(); i++) res.push_back({i, vec[i]});
        std::sort(res.begin(), res.end(), [cmp](const std::pair<size_t, T>& a, const std::pair<size_t, T>& b) {
            return cmp(a.second, b.second);
        });
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<std::pair<size_t, T>> essort(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::vector<std::pair<size_t, T>> res;
        res.reserve(vec.size());
        for (size_t i = 0; i < vec.size(); i++) res.push_back({i, vec[i]});
        std::stable_sort(res.begin(), res.end(), [cmp](const std::pair<size_t, T>& a, const std::pair<size_t, T>& b) {
            return cmp(a.second, b.second);
        });
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> uniq(std::vector<T> vec, Cmp cmp = Cmp{}) {
        auto eq = [&](const T& a, const T& b) {
            return !cmp(a, b) && !cmp(b, a);
        };
        vec.erase(std::unique(vec.begin(), vec.end(), eq), vec.end());
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> suniq(std::vector<T> vec, Cmp cmp = Cmp{}) { 
        std::sort(vec.begin(), vec.end(), cmp);
        auto eq = [&](const T& a, const T& b) {
            return !cmp(a, b) && !cmp(b, a);
        };
        vec.erase(std::unique(vec.begin(), vec.end(), eq), vec.end());
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> ssuniq(std::vector<T> vec, Cmp cmp = Cmp{}) { 
        std::stable_sort(vec.begin(), vec.end(), cmp);
        auto eq = [&](const T& a, const T& b) {
            return !cmp(a, b) && !cmp(b, a);
        };
        vec.erase(std::unique(vec.begin(), vec.end(), eq), vec.end());
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_uniq(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        auto eq = [&](const T& a, const T& b) {
            return !cmp(a, b) && !cmp(b, a);
        };
        vec.erase(std::unique(vec.begin(), vec.end(), eq), vec.end());
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_suniq(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::sort(vec.begin(), vec.end(), cmp);
        auto eq = [&](const T& a, const T& b) {
            return !cmp(a, b) && !cmp(b, a);
        };
        vec.erase(std::unique(vec.begin(), vec.end(), eq), vec.end());
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_ssuniq(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::stable_sort(vec.begin(), vec.end(), cmp);
        auto eq = [&](const T& a, const T& b) {
            return !cmp(a, b) && !cmp(b, a);
        };
        vec.erase(std::unique(vec.begin(), vec.end(), eq), vec.end());
        return vec;
    }

    template<
        typename T, typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline std::pair<std::vector<T>, std::vector<T>> part(const std::vector<T>& vec, F&& func) {
        std::vector<T> true_res, false_res;
        for (const auto& i : vec) {
            if (func(i)) true_res.push_back(i);
            else false_res.push_back(i);
        }
        return {true_res, false_res};
    }

    template<typename T>
    inline std::vector<T> shuffle(std::vector<T> vec) {
        gen_shuffle(vec.begin(), vec.end());
        return vec;
    }

    template<typename T>
    inline std::vector<T>& as_shuffle(std::vector<T>& vec) {
        gen_shuffle(vec.begin(), vec.end());
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<size_t> disc(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::vector<size_t> p(vec.size());
        std::iota(p.begin(), p.end(), 0);
        std::sort(p.begin(), p.end(), [&](size_t i, size_t j) {
            return cmp(vec[i], vec[j]);
        });
        std::vector<size_t> res(vec.size());
        for (size_t i = 0; i < p.size(); ++i) res[p[i]] = i;
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<size_t> discs(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::vector<size_t> p(vec.size());
        std::iota(p.begin(), p.end(), 0);
        std::stable_sort(p.begin(), p.end(), [&](size_t i, size_t j) {
            return cmp(vec[i], vec[j]);
        });
        std::vector<size_t> res(vec.size());
        for (size_t i = 0; i < p.size(); ++i) res[p[i]] = i;
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<size_t> discu(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return {};
        std::vector<size_t> p(vec.size());
        std::iota(p.begin(), p.end(), 0);
        std::sort(p.begin(), p.end(), [&](size_t i, size_t j) {
            return cmp(vec[i], vec[j]);
        });
        std::vector<size_t> res(vec.size());
        size_t rank = 0;
        res[p[0]] = rank;
        for (size_t i = 1; i < p.size(); ++i) {
            if (cmp(vec[p[i - 1]], vec[p[i]])) rank++;
            res[p[i]] = rank;
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<size_t> discr(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return {};
        std::vector<size_t> p(vec.size());
        std::iota(p.begin(), p.end(), 0);
        std::sort(p.begin(), p.end(), [&](size_t i, size_t j) {
            return cmp(vec[i], vec[j]);
        });
        std::vector<size_t> res(vec.size());
        res[p[0]] = 0;
        for (size_t i = 1; i < p.size(); ++i) {
            if (cmp(vec[p[i - 1]], vec[p[i]])) res[p[i]] = i;
            else res[p[i]] = res[p[i - 1]];
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<std::pair<size_t, T>> edisc(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::vector<size_t> p(vec.size());
        std::iota(p.begin(), p.end(), 0);
        std::sort(p.begin(), p.end(), [&](size_t i, size_t j) {
            return cmp(vec[i], vec[j]);
        });
        std::vector<std::pair<size_t, T>> res(vec.size());
        for (size_t i = 0; i < p.size(); i++) res[p[i]] = {i, vec[p[i]]};
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<std::pair<size_t, T>> ediscs(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        std::vector<size_t> p(vec.size());
        std::iota(p.begin(), p.end(), 0);
        std::stable_sort(p.begin(), p.end(), [&](size_t i, size_t j) {
            return cmp(vec[i], vec[j]);
        });
        std::vector<std::pair<size_t, T>> res(vec.size());
        for (size_t i = 0; i < p.size(); i++) res[p[i]] = {i, vec[p[i]]};
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<std::pair<size_t, T>> ediscu(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return {};
        std::vector<size_t> p(vec.size());
        std::iota(p.begin(), p.end(), 0);
        std::sort(p.begin(), p.end(), [&](size_t i, size_t j) {
            return cmp(vec[i], vec[j]);
        });
        std::vector<std::pair<size_t, T>> res(vec.size());
        size_t rank = 0;
        res[p[0]] = {rank, vec[p[0]]};
        for (size_t i = 1; i < p.size(); i++) {
            if (cmp(vec[p[i - 1]], vec[p[i]])) rank++;
            res[p[i]] = {rank, vec[p[i]]};
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<std::pair<size_t, T>> ediscr(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return {};
        std::vector<size_t> p(vec.size());
        std::iota(p.begin(), p.end(), 0);
        std::sort(p.begin(), p.end(), [&](size_t i, size_t j) {
            return cmp(vec[i], vec[j]);
        });
        std::vector<std::pair<size_t, T>> res(vec.size());
        res[p[0]] = {0, vec[p[0]]};
        for (size_t i = 1; i < p.size(); i++) {
            if (cmp(vec[p[i - 1]], vec[p[i]])) res[p[i]] = {i, vec[p[i]]};
            else res[p[i]] = {res[p[i - 1]].first, vec[p[i]]};
        }
        return res;
    }

    template<typename T, typename... Ts>
    inline std::vector<T> concat(const std::vector<T>& first, const std::vector<Ts>&... rest) {
        std::vector<T> res = first;
        (res.insert(res.end(), rest.begin(), rest.end()), ...);
        return res;
    }

    template<typename T, typename... Ts>
    inline std::vector<T>& as_concat(std::vector<T>& first, const std::vector<Ts>&... rest) {
        (first.insert(first.end(), rest.begin(), rest.end()), ...);
        return first;
    }

    template<typename T>
    inline std::vector<T> slice(const std::vector<T>& vec, size_t L, size_t R) {
        assert(L <= R && R <= vec.size());
        return std::vector<T>(vec.begin() + L, vec.begin() + R);
    }
    
    template<typename TC = void, typename T>
    inline auto presum(const std::vector<T>& vec) {
        using T1 = std::conditional_t<std::is_same_v<TC, void>, T, TC>;
        if (vec.empty()) return std::vector<T1>{};
        std::vector<T1> res(vec.size());
        res[0] = vec[0];
        for (size_t i = 1; i < vec.size(); i++) res[i] = res[i - 1] + vec[i];
        return res;
    }

    template<typename T>
    inline std::vector<T> diff(const std::vector<T>& vec) {
        if (vec.empty()) return {};
        std::vector<T> res(vec.size());
        res[0] = vec[0];
        for (size_t i = 1; i < vec.size(); i++) res[i] = vec[i] - vec[i - 1];
        return res;
    }

    template<typename TC = void, typename T>
    inline auto sufsum(const std::vector<T>& vec) {
        using T1 = std::conditional_t<std::is_same_v<TC, void>, T, TC>;
        if (vec.empty()) return std::vector<T1>{};
        std::vector<T1> res(vec.size());
        res.back() = vec.back();
        for (size_t i = vec.size() - 1; i-- > 0;) {
            res[i] = res[i + 1] + vec[i];
        }
        return res;
    }

    template<typename T>
    inline std::vector<T> rdiff(const std::vector<T>& vec) {
        std::vector<T> res(vec.size());
        if (vec.empty()) return res;
        res.back() = vec.back();
        for (size_t i = 0; i < vec.size() - 1; i++) {
            res[i] = vec[i] - vec[i + 1];
        }
        return res;
    }

    template<typename T>
    inline std::vector<T> sample(std::vector<T> vec, size_t k) {
        assert(k <= vec.size());
        as_shuffle(vec);
        vec.resize(k);
        return vec;
    }

    template<typename T>
    inline T choice(const std::vector<T>& vec) {
        assert(!vec.empty());
        return vec[randInt(0, vec.size() - 1)];
    }

    template<typename T, typename Cmp = std::less<void>>
    inline size_t amin(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t min_idx = 0;
        for (size_t i = 1; i < vec.size(); i++) {
            if (cmp(vec[i], vec[min_idx])) min_idx = i;
        }
        return min_idx;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline size_t amax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t max_idx = 0;
        for (size_t i = 1; i < vec.size(); i++) {
            if (cmp(vec[max_idx], vec[i])) max_idx = i;
        }
        return max_idx;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline size_t ramin(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t min_idx = vec.size() - 1;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            if (cmp(vec[i], vec[min_idx])) min_idx = i;
        }
        return min_idx;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline size_t ramax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t max_idx = vec.size() - 1;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            if (cmp(vec[max_idx], vec[i])) max_idx = i;
        }
        return max_idx;
    }
    
    template<typename T, typename Cmp = std::less<void>>
    inline const T& emin(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t min_idx = 0;
        for (size_t i = 1; i < vec.size(); i++) {
            if (cmp(vec[i], vec[min_idx])) min_idx = i;
        }
        return vec[min_idx];
    }

    template<typename T, typename Cmp = std::less<void>>
    inline const T& emax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t max_idx = 0;
        for (size_t i = 1; i < vec.size(); i++) {
            if (cmp(vec[max_idx], vec[i])) max_idx = i;
        }
        return vec[max_idx];
    }

    template<typename T, typename Cmp = std::less<void>>
    inline const T& remin(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t min_idx = vec.size() - 1;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            if (cmp(vec[i], vec[min_idx])) min_idx = i;
        }
        return vec[min_idx];
    }

    template<typename T, typename Cmp = std::less<void>>
    inline const T& remax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t max_idx = vec.size() - 1;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            if (cmp(vec[max_idx], vec[i])) max_idx = i;
        }
        return vec[max_idx];
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::pair<size_t, size_t> aminmax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t mn = 0, mx = 0;
        for (size_t i = 1; i < vec.size(); i++) {
            if (cmp(vec[i], vec[mn])) mn = i;
            if (cmp(vec[mx], vec[i])) mx = i;
        }
        return {mn, mx};
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::pair<const T&, const T&> eminmax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t mn = 0, mx = 0;
        for (size_t i = 1; i < vec.size(); i++) {
            if (cmp(vec[i], vec[mn])) mn = i;
            if (cmp(vec[mx], vec[i])) mx = i;
        }
        return {vec[mn], vec[mx]};
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::pair<size_t, size_t> raminmax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t mn = vec.size() - 1, mx = vec.size() - 1;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            if (cmp(vec[i], vec[mn])) mn = i;
            if (cmp(vec[mx], vec[i])) mx = i;
        }
        return {mn, mx};
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::pair<const T&, const T&> reminmax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        assert(!vec.empty());
        size_t mn = vec.size() - 1, mx = vec.size() - 1;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            if (cmp(vec[i], vec[mn])) mn = i;
            if (cmp(vec[mx], vec[i])) mx = i;
        }
        return {vec[mn], vec[mx]};
    }

    template<typename T>
    inline std::vector<T>& as_slice(std::vector<T>& vec, size_t L, size_t R) {
        assert(L <= R && R <= vec.size());
        vec.erase(vec.begin() + R, vec.end());
        vec.erase(vec.begin(), vec.begin() + L);
        return vec;
    }

    template<typename T>
    inline std::vector<T>& as_presum(std::vector<T>& vec) {
        if (vec.empty()) return vec;
        for (size_t i = 1; i < vec.size(); i++) vec[i] += vec[i - 1];
        return vec;
    }

    template<typename T>
    inline std::vector<T>& as_sufsum(std::vector<T>& vec) {
        if (vec.empty()) return vec;
        for (size_t i = vec.size() - 1; i-- > 0;) vec[i] += vec[i + 1];
        return vec;
    }

    template<typename T>
    inline std::vector<T>& as_diff(std::vector<T>& vec) {
        if (vec.empty()) return vec;
        for (size_t i = vec.size() - 1; i > 0; i--) vec[i] -= vec[i - 1];
        return vec;
    }

    template<typename T>
    inline std::vector<T>& as_rdiff(std::vector<T>& vec) {
        if (vec.empty()) return vec;
        for (size_t i = 0; i < vec.size() - 1; i++) vec[i] -= vec[i + 1];
        return vec;
    }

    template<typename T>
    inline std::vector<T>& as_sample(std::vector<T>& vec, size_t k) {
        assert(k <= vec.size());
        as_shuffle(vec);
        vec.resize(k);
        return vec;
    }

    template<
        typename T, typename F,
        typename = std::enable_if_t<std::is_invocable_v<F, T>>
    >
    inline auto group_by(const std::vector<T>& vec, F&& func) {
        using Key = std::invoke_result_t<F, T>;
        std::map<Key, std::vector<T>> res;
        for (const auto& v : vec) {
            res[func(v)].push_back(v);
        }
        return res;
    }

    template<typename T1, typename T2>
    inline std::vector<std::pair<T1, T2>> cart(const std::vector<T1>& v1, const std::vector<T2>& v2) {
        std::vector<std::pair<T1, T2>> res;
        res.reserve(v1.size() * v2.size());
        for (const auto& x : v1) {
            for (const auto& y : v2) {
                res.emplace_back(x, y);
            }
        }
        return res;
    }

    template<typename T1, typename T2>
    inline std::vector<std::vector<std::pair<T1, T2>>> cart2(const std::vector<T1>& v1, const std::vector<T2>& v2) {
        std::vector<std::vector<std::pair<T1, T2>>> res;
        res.reserve(v1.size());
        for (const auto& x : v1) {
            std::vector<std::pair<T1, T2>> row;
            row.reserve(v2.size());
            for (const auto& y : v2) {
                row.emplace_back(x, y);
            }
            res.push_back(std::move(row)); // 使用 move 避免拷贝，榨干性能
        }
        return res;
    }

    template<
        typename T1,
        typename T2,
        typename F,
        typename = std::enable_if_t<std::is_invocable_v<F, T1, T2>>
    >
    inline auto cart_with(const std::vector<T1>& v1, const std::vector<T2>& v2, F&& func) {
        using T3 = std::invoke_result_t<F, T1, T2>;
        std::vector<T3> res;
        res.reserve(v1.size() * v2.size());
        for (const auto& x : v1) {
            for (const auto& y : v2) {
                res.push_back(func(x, y));
            }
        }
        return res;
    }

    template<
        typename T1,
        typename T2,
        typename F,
        typename = std::enable_if_t<std::is_invocable_v<F, T1, T2>>
    >
    inline auto cart2_with(const std::vector<T1>& v1, const std::vector<T2>& v2, F&& func) {
        using T3 = std::invoke_result_t<F, T1, T2>;
        std::vector<std::vector<T3>> res;
        res.reserve(v1.size());
        for (const auto& x : v1) {
            std::vector<T3> row;
            row.reserve(v2.size());
            for (const auto& y : v2) {
                row.push_back(func(x, y));
            }
            res.push_back(std::move(row));
        }
        return res;
    }

    template<typename T>
    inline std::vector<std::pair<T, size_t>> rle(const std::vector<T>& vec) {
        if (vec.empty()) return {};
        std::vector<std::pair<T, size_t>> res;
        res.push_back({vec[0], 1});
        for (size_t i = 1; i < vec.size(); ++i) {
            if (vec[i] == res.back().first) res.back().second++;
            else res.push_back({vec[i], 1});
        }
        return res;
    }

    template<typename T>
    inline std::map<T, size_t> tally(const std::vector<T>& vec) {
        std::map<T, size_t> res;
        for (const auto& v : vec) res[v]++;
        return res;
    }

    template<typename T = int>
    inline std::vector<T> range(T n) {
        if constexpr (std::is_signed_v<T>) {
            assert(n >= 0);
            if (n < 0) return {};
        }
        std::vector<T> res;
        res.reserve((size_t) n);
        for (T i = 0; i < n; i++) res.push_back(i);
        return res;
    }

    template<typename T = int, typename S = T>
    inline std::vector<T> range(T l, T r, S step = 1) {
        static_assert(std::is_integral_v<T>, "gvec::range value type requires integral type");
        static_assert(std::is_integral_v<S>, "gvec::range step type requires integral type");
        assert(step != 0);
        std::vector<T> res;
        if (step > 0) {
            T s = (T) step;
            for (T i = l; i < r; ) {
                res.push_back(i);
                if (i > std::numeric_limits<T>::max() - s) break;
                T ni = i + s;
                if (ni >= r) break;
                i = ni;
            }
        }
        else {
            using US = std::make_unsigned_t<S>;
            US dec = (US) (-step);
            for (T i = l; i > r; ) {
                res.push_back(i);
                if constexpr (std::is_signed_v<T>) {
                    if (dec > (US)(std::numeric_limits<T>::max())) break;
                    T s = (T) dec;
                    if (i < std::numeric_limits<T>::min() + s) break;
                    T ni = i - s;
                    if (ni <= r) break;
                    i = ni;
                }
                else {
                    if (dec > i) break;
                    T ni = i - (T) dec;
                    if (ni <= r) break;
                    i = ni;
                }
            }
        }
        return res;
    }

    template<typename T>
    inline std::vector<T> rotl(const std::vector<T>& vec, int k) {
        if (vec.empty()) return {};
        int n = (int)vec.size();
        k %= n;
        if (k < 0) k += n;
        std::vector<T> res = vec;
        std::rotate(res.begin(), res.begin() + k, res.end());
        return res;
    }

    template<typename T>
    inline std::vector<T> rotr(const std::vector<T>& vec, int k) {
        if (vec.empty()) return {};
        int n = (int)vec.size();
        k %= n;
        if (k < 0) k += n;
        return rotl(vec, n - k);
    }

    template<typename T>
    inline std::vector<T>& as_rotl(std::vector<T>& vec, int k) {
        if (vec.empty()) return vec;
        int n = (int)vec.size();
        k %= n;
        if (k < 0) k += n;
        std::rotate(vec.begin(), vec.begin() + k, vec.end());
        return vec;
    }

    template<typename T>
    inline std::vector<T>& as_rotr(std::vector<T>& vec, int k) {
        if (vec.empty()) return vec;
        int n = (int)vec.size();
        k %= n;
        if (k < 0) k += n;
        return as_rotl(vec, n - k);
    }

    template<
        typename T,
        typename T1,
        typename = std::enable_if_t<std::is_convertible_v<T1, size_t>>
    >
    inline std::vector<T> select(const std::vector<T>& vec, const std::vector<T1>& idx) {
        std::vector<T> res;
        res.reserve(idx.size());
        for (auto i : idx) {
            assert((size_t) i < vec.size());
            res.push_back(vec[(size_t) i]);
        }
        return res;
    }

    template<
        typename T,
        typename T1,
        typename = std::enable_if_t<std::is_convertible_v<T1, size_t>>
    >
    inline std::vector<T> rmat(const std::vector<T>& vec, const std::vector<T1>& idx) {
        std::vector<T> res;
        std::vector<bool> tmp(vec.size(), false);
        res.reserve(vec.size());
        for (auto i : idx) {
            size_t p = (size_t)i;
            assert(p < vec.size());
            tmp[p] = true;
        }
        for (size_t i = 0; i < vec.size(); i++) {
            if (!tmp[i]) res.push_back(vec[i]);
        }
        return res;
    }

    template<
        typename T,
        typename T1,
        typename = std::enable_if_t<std::is_convertible_v<T1, size_t>>
    >
    inline std::vector<T> perm(const std::vector<T>& vec, const std::vector<T1>& P) {
        assert(P.size() == vec.size());
        return select(vec, P);
    }

    template<
        typename T,
        typename T1,
        typename = std::enable_if_t<
            std::is_convertible_v<T1, size_t> &&
            std::is_copy_constructible_v<T>
        >
    >
    inline std::vector<T> iperm(const std::vector<T>& vec, const std::vector<T1>& P) {
        assert(P.size() == vec.size());
    #ifndef NDEBUG
        std::vector<bool> vis(P.size(), false);
        for (size_t i = 0; i < P.size(); i++) {
            size_t p = (size_t)P[i];
            assert(p < P.size());
            assert(!vis[p]);
            vis[p] = true;
        }
    #endif
        if constexpr (std::is_default_constructible_v<T> && std::is_copy_assignable_v<T>) {
            std::vector<T> res(vec.size());
            for (size_t i = 0; i < vec.size(); i++) {
                res[(size_t) P[i]] = vec[i];
            }
            return res;
        }
        else {
            std::vector<size_t> inv(P.size());
            for (size_t i = 0; i < P.size(); i++) {
                inv[(size_t) P[i]] = i;
            }
            return select(vec, inv);
        }
    }

    template<typename T>
    inline std::vector<std::vector<T>> window(const std::vector<T>& vec, size_t k) {
        assert(k > 0);
        if (vec.size() < k) return {};
        std::vector<std::vector<T>> res;
        res.reserve(vec.size() - k + 1);
        for (size_t i = 0; i <= vec.size() - k; i++) {
            std::vector<T> tmp;
            tmp.reserve(k);
            for (size_t j = 0; j < k; j++) tmp.push_back(vec[i + j]);
            res.push_back(std::move(tmp));
        }
        return res;
    }

    template<typename T>
    inline std::vector<std::pair<T, T>> adj(const std::vector<T>& vec) {
        if (vec.size() < 2) return {};
        std::vector<std::pair<T, T>> res;
        res.reserve(vec.size() - 1);
        for (size_t i = 0; i < vec.size() - 1; i++) {
            res.push_back({vec[i], vec[i + 1]});
        }
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline std::optional<size_t> find_if(const std::vector<T>& vec, F&& func) {
        for (size_t i = 0; i < vec.size(); i++) {
            if (func(vec[i])) return i;
        }
        return std::nullopt;
    }

    template<typename T>
    inline std::optional<size_t> find(const std::vector<T>& vec, const T& value) {
        for (size_t i = 0; i < vec.size(); i++) {
            if (vec[i] == value) return i;
        }
        return std::nullopt;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline size_t count_if(const std::vector<T>& vec, F&& func) {
        size_t res = 0;
        for (const auto& v : vec) {
            if (func(v)) res++;
        }
        return res;
    }

    template<typename T>
    inline size_t count(const std::vector<T>& vec, const T& value) {
        size_t res = 0;
        for (const auto& v : vec) {
            if (v == value) res++;
        }
        return res;
    }

    template<typename T>
    inline bool contains(const std::vector<T>& vec, const T& value) {
        return find(vec, value).has_value();
    }

    template<typename T>
    inline std::pair<T, size_t> mode(const std::vector<T>& vec) {
        assert(!vec.empty());
        auto cnt = tally(vec);
        T best = vec[0];
        size_t best_cnt = cnt[best];
        for (const auto& v : vec) {
            size_t cur = cnt[v];
            if (cur > best_cnt) {
                best = v;
                best_cnt = cur;
            }
        }
        return {best, best_cnt};
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<std::pair<T, size_t>> freq(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        auto cnt = tally(vec);
        std::vector<std::pair<T, size_t>> res;
        res.reserve(cnt.size());
        for (const auto&[value, c] : cnt) res.push_back({value, c});
        std::sort(res.begin(), res.end(), [&](const auto& a, const auto& b) {
            if (a.second != b.second) return a.second > b.second;
            return cmp(a.first, b.first);
        });
        return res;
    }

    template<typename T>
    inline std::vector<T> irle(const std::vector<std::pair<T, size_t>>& vec) {
        size_t total = 0;
        for (const auto&[value, count] : vec) total += count;
        std::vector<T> res;
        res.reserve(total);
        for (const auto&[value, count] : vec) {
            for (size_t i = 0; i < count; i++) res.push_back(value);
        }
        return res;
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline std::vector<std::vector<T>> split_when(const std::vector<T>& vec, F&& func) {
        std::vector<std::vector<T>> res;
        std::vector<T> cur;
        for (const auto& v : vec) {
            if (func(v)) {
                if (!cur.empty()) {
                    res.push_back(std::move(cur));
                    cur.clear();
                }
            }
            else {
                cur.push_back(v);
            }
        }
        if (!cur.empty()) res.push_back(std::move(cur));
        return res;
    }

    template<typename T>
    inline std::vector<std::vector<T>> split_by(const std::vector<T>& vec, const T& sep) {
        return split_when(vec, [&](const T& v) {
            return v == sep;
        });
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline std::vector<std::vector<T>> esplit_when(const std::vector<T>& vec, F&& func) {
        std::vector<std::vector<T>> res;
        std::vector<T> cur;
        for (const auto& v : vec) {
            if (func(v)) {
                res.push_back(std::move(cur));
                cur.clear();
            }
            else {
                cur.push_back(v);
            }
        }
        res.push_back(std::move(cur));
        return res;
    }

    template<typename T>
    inline std::vector<std::vector<T>> esplit_by(const std::vector<T>& vec, const T& sep) {
        return esplit_when(vec, [&](const T& v) {
            return v == sep;
        });
    }

    template<
        typename T,
        typename F,
        typename = std::enable_if_t<std::is_invocable_r_v<bool, F, T>>
    >
    inline size_t ppoint(const std::vector<T>& vec, F&& func) {
        size_t l = 0, r = vec.size();
        while (l < r) {
            size_t mid = (l + r) >> 1;
            if (func(vec[mid])) l = mid + 1;
            else r = mid;
        }
        return l;
    }

    template<typename T1, typename T2>
    inline std::pair<std::vector<T1>, std::vector<T2>> unzip(const std::vector<std::pair<T1, T2>>& vec) {
        std::vector<T1> first;
        std::vector<T2> second;
        first.reserve(vec.size());
        second.reserve(vec.size());
        for (const auto&[x, y] : vec) {
            first.push_back(x);
            second.push_back(y);
        }
        return {first, second};
    }

    template<typename... Ts>
    inline auto unzip(const std::vector<std::tuple<Ts...>>& vec) {
        using Tuple = std::tuple<Ts...>;
        auto res = detail::make_tuple_vectors<Tuple>();
        constexpr size_t N = sizeof...(Ts);
        detail::unzip_tuple_reserve(res, vec.size(), std::make_index_sequence<N>{});
        for (const auto& t : vec) {
            detail::unzip_tuple_push(res, t, std::make_index_sequence<N>{});
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> premin(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return {};
        std::vector<T> res(vec.size());
        res[0] = vec[0];
        for (size_t i = 1; i < vec.size(); i++) {
            res[i] = cmp(vec[i], res[i - 1]) ? vec[i] : res[i - 1];
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> premax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return {};
        std::vector<T> res(vec.size());
        res[0] = vec[0];
        for (size_t i = 1; i < vec.size(); i++) {
            res[i] = cmp(res[i - 1], vec[i]) ? vec[i] : res[i - 1];
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> sufmin(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return {};
        std::vector<T> res(vec.size());
        res.back() = vec.back();
        for (size_t i = vec.size() - 1; i-- > 0;) {
            res[i] = cmp(vec[i], res[i + 1]) ? vec[i] : res[i + 1];
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T> sufmax(const std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return {};
        std::vector<T> res(vec.size());
        res.back() = vec.back();
        for (size_t i = vec.size() - 1; i-- > 0;) {
            res[i] = cmp(res[i + 1], vec[i]) ? vec[i] : res[i + 1];
        }
        return res;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_premin(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        for (size_t i = 1; i < vec.size(); i++) {
            if (cmp(vec[i - 1], vec[i])) vec[i] = vec[i - 1];
        }
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_premax(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        for (size_t i = 1; i < vec.size(); i++) {
            if (cmp(vec[i], vec[i - 1])) vec[i] = vec[i - 1];
        }
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_sufmin(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return vec;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            if (cmp(vec[i + 1], vec[i])) vec[i] = vec[i + 1];
        }
        return vec;
    }

    template<typename T, typename Cmp = std::less<void>>
    inline std::vector<T>& as_sufmax(std::vector<T>& vec, Cmp cmp = Cmp{}) {
        if (vec.empty()) return vec;
        for (size_t i = vec.size() - 1; i-- > 0;) {
            if (cmp(vec[i], vec[i + 1])) vec[i] = vec[i + 1];
        }
        return vec;
    }
}