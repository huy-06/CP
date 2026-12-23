#include <cmath>
#include <concepts>
#include <type_traits>

#include "../../../traits/is_fraction.hpp"
#include "../../../traits/is_real.hpp"

#ifndef CP_ALG_MATH_ARITH_LOG
#define CP_ALG_MATH_ARITH_LOG
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Logarit tự nhiên `ln(x)`.
 */
template <typename Tp>
constexpr auto log(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::log(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::log(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::log(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::log: unsupported type");
    }
}

/**
 * @brief Logarit cơ số 10.
 */
template <typename Tp>
constexpr auto log10(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::log10(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::log10(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::log10(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::log10: unsupported type");
    }
}

/**
 * @brief Logarit cơ số `a` của `b`.
 */
template <typename T1, typename T2>
constexpr auto log(const T1& a, const T2& b) {
    return log(b) / log(a);
}

/**
 * @brief Phần nguyên dưới `floor(log_a(b))`.
 */
template <typename T1, typename T2>
constexpr int log_floor(T1 a_in, T2 b_in) requires (std::integral<T1> && std::integral<T2>) {
    using com_t = std::common_type_t<T1, T2>;
    com_t a = static_cast<com_t>(a_in);
    com_t b = static_cast<com_t>(b_in);

    if (a <= 1 || b <= 0) {
        return 0;
    }

    int res = 0;
    while (b >= a) {
        b /= a;
        res++;
    }
    return res;
}

/**
 * @brief Phần nguyên trên `ceil(log_a(b))`.
 */
template <typename T1, typename T2>
constexpr int log_ceil(T1 a_in, T2 b_in) requires (std::integral<T1> && std::integral<T2>) {
    using com_t = std::common_type_t<T1, T2>;
    com_t a = static_cast<com_t>(a_in);
    com_t b = static_cast<com_t>(b_in);

    if (a <= 1 || b <= 0) {
        return 0;
    }

    int res = 0;
    bool is_square = true;

    while (b >= a) {
        if (b % a != 0) {
            is_square = false;
        }
        b /= a;
        res++;
    }

    if (b > 1) {
        is_square = false;
    }

    return is_square ? res : res + 1;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
