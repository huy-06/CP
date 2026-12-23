#include <cmath>
#include <type_traits>

#include "../../../traits/is_bigint.hpp"
#include "../../../traits/is_float128.hpp"
#include "../../../traits/is_fraction.hpp"
#include "../../../traits/is_real.hpp"

#ifndef CP_ALG_MATH_ARITH_CLASSIFY
#define CP_ALG_MATH_ARITH_CLASSIFY
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Kiểm tra giá trị `NaN` (tương thích `std::isnan`).
 */
template <typename Tp>
constexpr bool isnan(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::fraction<base_t>) {
        using val_t = typename base_t::value_type;
        return x.den() == val_t(0) && x.num() == val_t(0);
    } else if constexpr (traits::real<base_t> || traits::float128<base_t>) {
        return std::isnan(static_cast<long double>(x.val()));
    } else if constexpr (std::is_floating_point_v<base_t>) {
        return std::isnan(x);
    } else {
        return false;
    }
}

/**
 * @brief Kiểm tra giá trị vô cực `±inf` (tương thích `std::isinf`).
 */
template <typename Tp>
constexpr bool isinf(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::fraction<base_t>) {
        using val_t = typename base_t::value_type;
        return x.den() == val_t(0) && x.num() != val_t(0);
    } else if constexpr (traits::real<base_t> || traits::float128<base_t>) {
        return std::isinf(static_cast<long double>(x.val()));
    } else if constexpr (std::is_floating_point_v<base_t>) {
        return std::isinf(x);
    } else {
        return false;
    }
}

/**
 * @brief Kiểm tra giá trị hữu hạn (tương thích `std::isfinite`).
 */
template <typename Tp>
constexpr bool isfinite(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::fraction<base_t>) {
        using val_t = typename base_t::value_type;
        return x.den() != val_t(0);
    } else if constexpr (traits::real<base_t> || traits::float128<base_t>) {
        return std::isfinite(static_cast<long double>(x.val()));
    } else if constexpr (std::is_floating_point_v<base_t>) {
        return std::isfinite(x);
    } else {
        return true;
    }
}

/**
 * @brief Kiểm tra giá trị có bằng 0 hay không.
 */
template <typename Tp>
constexpr bool iszero(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::fraction<base_t>) {
        using val_t = typename base_t::value_type;
        return x.den() != val_t(0) && x.num() == val_t(0);
    } else if constexpr (traits::bigint<base_t>) {
        return x.is_zero();
    } else {
        return x == base_t(0);
    }
}

/**
 * @brief Kiểm tra giá trị có phải số nguyên hay không.
 */
template <typename Tp>
constexpr bool isint(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::fraction<base_t>) {
        using val_t = typename base_t::value_type;
        return x.den() == val_t(1);
    } else if constexpr (std::is_floating_point_v<base_t>) {
        return std::isfinite(x) && std::floor(x) == x;
    } else if constexpr (traits::real<base_t>) {
        auto v = x.val();
        return std::isfinite(v) && std::floor(v) == v;
    } else {
        return true;
    }
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
