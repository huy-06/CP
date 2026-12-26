#include <cmath>
#include <type_traits>

#include "../../../../cst/real.hpp"

#ifndef CP_ALG_MATH_ARITH_BUILTIN_TRIG
#define CP_ALG_MATH_ARITH_BUILTIN_TRIG
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto sin(const Tp& x) {
    return std::sin(x);
}

template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto cos(const Tp& x) {
    return std::cos(x);
}

template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto tan(const Tp& x) {
    return std::tan(x);
}

template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto asin(const Tp& x) {
    return std::asin(x);
}

template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto acos(const Tp& x) {
    return std::acos(x);
}

template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto atan(const Tp& x) {
    return std::atan(x);
}

template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto atan2(const Tp& y, const Tp& x) {
    return std::atan2(y, x);
}

/**
 * @brief Chuyển đổi góc từ độ (degrees) sang radian dùng hằng số `cst::pi`.
 */
template <typename Tp>
constexpr Tp deg_to_rad(const Tp& deg) {
    return deg * static_cast<Tp>(cst::pi) / static_cast<Tp>(180);
}

/**
 * @brief Chuyển đổi góc từ radian sang độ (degrees) dùng hằng số `cst::pi`.
 */
template <typename Tp>
constexpr Tp rad_to_deg(const Tp& rad) {
    return rad * static_cast<Tp>(180) / static_cast<Tp>(cst::pi);
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
