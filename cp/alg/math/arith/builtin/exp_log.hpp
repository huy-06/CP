#include <cmath>
#include <concepts>
#include <type_traits>

#ifndef CP_ALG_MATH_ARITH_BUILTIN_EXP_LOG
#define CP_ALG_MATH_ARITH_BUILTIN_EXP_LOG
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Hàm mũ tự nhiên `e^x`.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto exp(const Tp& x) {
    return std::exp(x);
}

/**
 * @brief Logarit tự nhiên `ln(x)`.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto log(const Tp& x) {
    return std::log(x);
}

/**
 * @brief Logarit cơ số 10.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto log10(const Tp& x) {
    return std::log10(x);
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
    bool is_exact = true;

    while (b >= a) {
        if (b % a != 0) {
            is_exact = false;
        }
        b /= a;
        res++;
    }

    if (b > 1) {
        is_exact = false;
    }

    return is_exact ? res : res + 1;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
