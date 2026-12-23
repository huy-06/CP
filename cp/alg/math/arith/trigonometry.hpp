#include <cmath>
#include <type_traits>

#include "../../../cst/real.hpp"
#include "../../../traits/is_fraction.hpp"
#include "../../../traits/is_real.hpp"

#ifndef CP_ALG_MATH_ARITH_TRIGONOMETRY
#define CP_ALG_MATH_ARITH_TRIGONOMETRY
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
constexpr auto sin(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::sin(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::sin(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::sin(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::sin: unsupported type");
    }
}

template <typename Tp>
constexpr auto cos(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::cos(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::cos(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::cos(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::cos: unsupported type");
    }
}

template <typename Tp>
constexpr auto tan(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::tan(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::tan(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::tan(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::tan: unsupported type");
    }
}

template <typename Tp>
constexpr auto asin(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::asin(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::asin(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::asin(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::asin: unsupported type");
    }
}

template <typename Tp>
constexpr auto acos(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::acos(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::acos(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::acos(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::acos: unsupported type");
    }
}

template <typename Tp>
constexpr auto atan(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::atan(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::atan(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::atan(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::atan: unsupported type");
    }
}

template <typename Tp>
constexpr auto atan2(const Tp& y, const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::atan2(static_cast<long double>(y), static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::atan2(y.val(), x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::atan2(y, x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::atan2: unsupported types");
    }
}

/**
 * @brief Chuyển đổi góc từ độ (degrees) sang radian dùng hằng số cst::pi.
 */
template <typename Tp>
constexpr Tp deg_to_rad(const Tp& deg) {
    return deg * static_cast<Tp>(cst::pi) / static_cast<Tp>(180);
}

/**
 * @brief Chuyển đổi góc từ radian sang độ (degrees) dùng hằng số cst::pi.
 */
template <typename Tp>
constexpr Tp rad_to_deg(const Tp& rad) {
    return rad * static_cast<Tp>(180) / static_cast<Tp>(cst::pi);
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
