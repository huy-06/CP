#include <cmath>
#include <type_traits>

#ifndef CP_ALG_MATH_ARITH_ARITHMETIC
#define CP_ALG_MATH_ARITH_ARITHMETIC
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
constexpr auto abs(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::abs(x);
}

template <typename Tp>
constexpr auto abs(const Tp& x) -> decltype(x.eps(), Tp()) {
    return (x < Tp(0)) ? -x : x;
}

template <typename Tp>
constexpr auto abs(const Tp& x) -> decltype(x.mod(), Tp()) {
    return x;
}

template <typename T1, typename T2>
constexpr auto pow(T1 base, T2 exp) {
    if constexpr (requires { base.pow(exp); }) {
        return base.pow(exp);
    } else if constexpr (std::is_integral_v<T2>) {
        T1 res = T1(1);
        while (exp > 0) {
            if (exp & 1)
                res *= base;
            base *= base;
            exp >>= 1;
        }
        return res;
    } else {
        return std::pow(base, exp);
    }
}

/**
 * @brief Tính nghịch đảo nhân của một giá trị `x`.
 *
 * Tự động gọi `x.inv()` nếu kiểu `Tp` hỗ trợ (ví dụ `modint`), ngược lại trả về `Tp(1) / x`.
 *
 * @tparam Tp Kiểu giá trị đầu vào.
 * @param x Giá trị cần lấy nghịch đảo (khác `0` / khả nghịch).
 * @return Giá trị nghịch đảo `x^-1`.
 */
template <typename Tp>
constexpr Tp inv(const Tp& x) {
    if constexpr (requires(Tp v) { v.inv(); }) {
        return x.inv();
    } else {
        return Tp(1) / x;
    }
}

template <typename Tp>
constexpr auto sqrt(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::sqrt(x);
}

template <typename Tp>
constexpr auto sqrt(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::sqrt(x.val()));
}

template <typename Tp>
constexpr auto sqrt(const Tp& x) -> decltype(x.mod(), Tp()) {
    if (x == 0) 
        return Tp(0);

    using value_type = typename Tp::value_type;

    value_type p = Tp::mod();
    if (x.pow((p - 1) / 2) != 1) 
        return -1;
    if (p % 4 == 3) 
        return x.pow((p + 1) / 4);

    value_type s = 0;
    value_type q = p - 1;
    while ((q & 1) == 0) {
        q >>= 1;
        ++s;
    }

    Tp z = 2;
    while (z.pow(p - 1) / 2 == 1) {
        ++z;
    }

    Tp c = z.pow(q);
    Tp r = x.pow((q + 1) / 2);
    Tp t = x.pow(q);
    value_type m = s;

    while (t != 1) {
        int i = 1;
        Tp tmp = t * t;

        while (tmp != 1) {
            tmp *= tmp;
            ++i;
        }

        Tp b = c;
        for (int j = 0; j < m - i - 1; ++j) {
            b *= b;
        }

        m = i;
        c = b * b;
        t *= c;
        r *= b;
    }

    return r;
}

template <typename Tp>
constexpr auto cbrt(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::cbrt(x);
}

template <typename Tp>
constexpr auto cbrt(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::cbrt(x.val()));
}

template <typename Tp>
constexpr auto log(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::log(x);
}

template <typename Tp>
constexpr auto log(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::log(x.val()));
}

template <typename Tp>
constexpr auto log10(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::log10(x);
}

template <typename Tp>
constexpr auto log10(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::log10(x.val()));
}

template <typename T1, typename T2>
constexpr auto log(const T1& a, const T2& b) -> decltype(std::log(b) / std::log(a)) {
    return std::log(b) / std::log(a);
}

template <typename Tp>
constexpr auto log(const Tp& a, const Tp& b) -> decltype(b.eps(), Tp()) {
    return log(b) / log(a);
}

template <typename T1, typename T2>
constexpr auto log_floor(T1 a_in, T2 b_in) -> typename std::enable_if<std::is_integral<T1>::value && std::is_integral<T2>::value, int>::type {
    using com_t = typename std::common_type<T1, T2>::type;

    com_t a = static_cast<com_t>(a_in);
    com_t b = static_cast<com_t>(b_in);
    
    if (a <= 1 || b <= 0) 
        return 0;

    int res = 0;
    while (b >= a) {
        b /= a;
        res++;
    }
    return res;
}

template <typename T1, typename T2>
constexpr auto log_ceil(T1 a_in, T2 b_in) -> typename std::enable_if<std::is_integral<T1>::value && std::is_integral<T2>::value, int>::type {
    using com_t = typename std::common_type<T1, T2>::type;
    com_t a = static_cast<com_t>(a_in);
    com_t b = static_cast<com_t>(b_in);
    
    if (a <= 1 || b <= 0) 
        return 0;

    int res = 0;
    bool is_perfect_power = true;
    
    while (b >= a) {
        if (b % a != 0) 
            is_perfect_power = false;
        b /= a;
        res++;
    }
    
    if (b > 1) 
        is_perfect_power = false;

    return is_perfect_power ? res : res + 1;
}

template <typename Tp>
constexpr auto exp(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::exp(x);
}

template <typename Tp>
constexpr auto exp(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::exp(x.val()));
}

template <typename Tp>
constexpr auto sin(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::sin(x);
}

template <typename Tp>
constexpr auto sin(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::sin(x.val()));
}

template <typename Tp>
constexpr auto cos(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::cos(x);
}

template <typename Tp>
constexpr auto cos(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::cos(x.val()));
}

template <typename Tp>
constexpr auto tan(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::tan(x);
}

template <typename Tp>
constexpr auto tan(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::tan(x.val()));
}

template <typename Tp>
constexpr auto asin(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::asin(x);
}

template <typename Tp>
constexpr auto asin(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::asin(x.val()));
}

template <typename Tp>
constexpr auto acos(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::acos(x);
}

template <typename Tp>
constexpr auto acos(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::acos(x.val()));
}

template <typename Tp>
constexpr auto atan(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::atan(x);
}

template <typename Tp>
constexpr auto atan(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::atan(x.val()));
}

template <typename Tp>
constexpr auto atan2(const Tp& y, const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::atan2(y, x);
}

template <typename Tp>
constexpr auto atan2(const Tp& y, const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::atan2(y.val(), x.val()));
}

template <typename Tp>
constexpr auto floor(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::floor(x);
}

template <typename Tp>
constexpr auto floor(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::floor(x.val()));
}

template <typename Tp>
constexpr auto ceil(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::ceil(x);
}

template <typename Tp>
constexpr auto ceil(const Tp& x) -> decltype(x.eps(), Tp()) { 
    return Tp(std::ceil(x.val()));
}

template <typename Tp>
constexpr auto round(const Tp& x) -> typename std::enable_if<std::is_arithmetic<Tp>::value, Tp>::type {
    return std::round(x);
}

template <typename Tp>
constexpr auto round(const Tp& x) -> decltype(x.eps(), Tp()) {
    return Tp(std::round(x.val()));
}

} // namespace math
} // namespace alg
} // namespace cp
#endif