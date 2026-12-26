#include <cmath>
#include <type_traits>

#ifndef CP_ALG_MATH_ARITH_BUILTIN_CLASSIFY
#define CP_ALG_MATH_ARITH_BUILTIN_CLASSIFY
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Kiểm tra giá trị `NaN` (tương thích `std::isnan`).
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr bool isnan(const Tp& x) noexcept {
    if constexpr (std::is_floating_point_v<std::remove_cvref_t<Tp>>) {
        return std::isnan(x);
    } else {
        return false;
    }
}

/**
 * @brief Kiểm tra giá trị vô cực `±inf` (tương thích `std::isinf`).
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr bool isinf(const Tp& x) noexcept {
    if constexpr (std::is_floating_point_v<std::remove_cvref_t<Tp>>) {
        return std::isinf(x);
    } else {
        return false;
    }
}

/**
 * @brief Kiểm tra giá trị hữu hạn (tương thích `std::isfinite`).
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr bool isfinite(const Tp& x) noexcept {
    if constexpr (std::is_floating_point_v<std::remove_cvref_t<Tp>>) {
        return std::isfinite(x);
    } else {
        return true;
    }
}

/**
 * @brief Kiểm tra giá trị có bằng 0 hay không.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr bool iszero(const Tp& x) noexcept {
    return x == std::remove_cvref_t<Tp>(0);
}

/**
 * @brief Kiểm tra giá trị có phải số nguyên hay không.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr bool isint(const Tp& x) noexcept {
    if constexpr (std::is_floating_point_v<std::remove_cvref_t<Tp>>) {
        return std::isfinite(x) && std::floor(x) == x;
    } else {
        return true;
    }
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
