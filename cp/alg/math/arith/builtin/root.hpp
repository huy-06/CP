#include <cmath>
#include <type_traits>

#ifndef CP_ALG_MATH_ARITH_BUILTIN_ROOT
#define CP_ALG_MATH_ARITH_BUILTIN_ROOT
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Căn bậc hai cho kiểu số cơ bản.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto sqrt(const Tp& x) {
    return std::sqrt(x);
}

/**
 * @brief Căn bậc hai nguyên `floor(sqrt(n))`.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr Tp isqrt(const Tp& n) {
    if (n <= Tp(1)) {
        return n < Tp(0) ? Tp(0) : n;
    }
    Tp r = static_cast<Tp>(std::sqrt(static_cast<long double>(n)));
    if (r <= 0) {
        r = 1;
    }
    while (r > n / r) {
        --r;
    }
    while (r < n / (r + 1)) {
        ++r;
    }
    return r;
}

/**
 * @brief Căn bậc ba cho kiểu số cơ bản.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto cbrt(const Tp& x) {
    return std::cbrt(x);
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
