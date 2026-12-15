#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <numeric>
#include <string>
#include <type_traits>
#include <vector>
#include "../alg/math/num/euclid.hpp"

#ifndef CP_CPPX_ALGO
#define CP_CPPX_ALGO

namespace cp {

using std::abs;
using std::ceil;
using std::swap;
using alg::math::gcd;
using alg::math::lcm;

template <typename Tp>
constexpr int64_t len(const Tp& a) {
    return static_cast<int64_t>(a.size());
}

template <typename T1, typename T2>
constexpr auto min(const T1& a, const T2& b) -> std::common_type_t<T1, T2> {
    using type = std::common_type_t<T1, T2>;
    return a < b ? static_cast<type>(a) : static_cast<type>(b);
}

template <typename T1, typename T2, typename... Args>
constexpr auto min(const T1& a, const T2& b, const Args&... args) -> std::common_type_t<T1, T2, Args...> {
    return min(min(a, b), args...);
}

template <typename Tp>
constexpr Tp min(const std::vector<Tp>& a) {
    return *std::min_element(a.begin(), a.end());
}

template <typename T1, typename T2>
constexpr auto max(const T1& a, const T2& b) -> std::common_type_t<T1, T2> {
    using type = std::common_type_t<T1, T2>;
    return b < a ? static_cast<type>(a) : static_cast<type>(b);
}

template <typename T1, typename T2, typename... Args>
constexpr auto max(const T1& a, const T2& b, const Args&... args) -> std::common_type_t<T1, T2, Args...> {
    return max(max(a, b), args...);
}

template <typename Tp>
constexpr Tp max(const std::vector<Tp>& a) {
    return *std::max_element(a.begin(), a.end());
}

template <typename Tp>
constexpr Tp sum(const std::vector<Tp>& a) {
    return std::accumulate(a.begin(), a.end(), Tp());
}

template <typename Tp>
constexpr int64_t count(const std::vector<Tp>& a, const Tp& x) {
    return static_cast<int64_t>(std::count(a.begin(), a.end(), x));
}

constexpr int64_t count(const std::string& a, char x) {
    return static_cast<int64_t>(std::count(a.begin(), a.end(), x));
}

template <typename Tp>
constexpr int64_t find(const std::vector<Tp>& a, const Tp& x) {
    return static_cast<int64_t>(std::find(a.begin(), a.end(), x) - a.begin());
}

template <typename Tp>
constexpr int64_t lower_bound(const std::vector<Tp>& a, const Tp& x) {
    return static_cast<int64_t>(std::lower_bound(a.begin(), a.end(), x) - a.begin());
}

template <typename Tp>
constexpr int64_t upper_bound(const std::vector<Tp>& a, const Tp& x) {
    return static_cast<int64_t>(std::upper_bound(a.begin(), a.end(), x) - a.begin());
}

template <typename Tp>
constexpr Tp rev(Tp a) {
    std::reverse(a.begin(), a.end());
    return a;
}

template <typename Tp>
constexpr Tp sort(Tp a, bool desc = false) {
    if (desc) std::sort(a.rbegin(), a.rend());
    else std::sort(a.begin(), a.end());
    return a;
}

template <typename Tp, typename Fun>
constexpr Tp sort(Tp a, Fun f) {
    std::sort(a.begin(), a.end(), f);
    return a;
}

template <typename Tp>
constexpr Tp unique(Tp a) {
    a = sort(std::move(a));
    a.erase(std::unique(a.begin(), a.end()), a.end());
    return a;
}

template <typename Tp = int64_t>
constexpr std::vector<Tp> iota(int64_t n, const Tp& start = 0) {
    std::vector<Tp> a(static_cast<std::size_t>(n));
    std::iota(a.begin(), a.end(), Tp(start));
    return a;
}

template <typename Tp>
constexpr std::vector<Tp> nvec() {
    return std::vector<Tp>();
}

template <typename Tp>
constexpr std::vector<Tp> nvec(int64_t n, const Tp& v = Tp()) {
    return std::vector<Tp>(static_cast<std::size_t>(n), v);
}

template <typename Tp>
constexpr Tp sqrt(const Tp& n) {
    Tp l = 0, r = n, ans = 0;
    while (l <= r) {
        Tp m = l + ((r - l) >> 1);
        if (m <= n / m) {
            ans = m;
            l = m + 1;
        } else {
            r = m - 1;
        }
    }
    return ans;
}

template <typename... Args>
inline void inc(Args&... args) {
    ((void)++args, ...);
}

template <typename... Args>
inline void dec(Args&... args) {
    ((void)--args, ...);
}

template <typename T1, typename T2>
constexpr bool umin(T1& a, const T2& b) {
    if (b < a) {
        a = b;
        return true;
    }
    return false;
}

template <typename T1, typename T2>
constexpr bool umax(T1& a, const T2& b) {
    if (a < b) {
        a = b;
        return true;
    }
    return false;
}

template <typename Tp>
Tp slice(const Tp& a, int64_t l, int64_t r) {
    const int64_t n = static_cast<int64_t>(a.size());
    if (l < 0) l += n;
    if (r < 0) r += n;
    l = max(l, int64_t{0});
    r = min(r, n);
    if (l >= r) return Tp();
    return Tp(std::begin(a) + l, std::begin(a) + r);
}

template <typename Tp>
constexpr int64_t popcount(const Tp& x) {
    return static_cast<int64_t>(std::popcount(static_cast<std::make_unsigned_t<Tp>>(x)));
}

} // namespace cp

#endif // CP_CPPX_ALGO
