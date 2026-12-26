#include "../builtin/arith.hpp"
#include "../../../../ds/math/arith/real.hpp"

#ifndef CP_ALG_MATH_ARITH_TYPES_REAL
#define CP_ALG_MATH_ARITH_TYPES_REAL
namespace cp {
namespace alg {
namespace math {

template <auto EPS>
constexpr ds::real<EPS> abs(const ds::real<EPS>& x) noexcept {
    return (x < ds::real<EPS>(0)) ? -x : x;
}

template <auto EPS>
constexpr ds::real<EPS> uabs(const ds::real<EPS>& x) noexcept {
    return abs(x);
}

template <auto EPS>
constexpr int sign(const ds::real<EPS>& x) noexcept {
    return sign(x.val());
}

template <auto EPS>
constexpr ds::real<EPS> inv(const ds::real<EPS>& x) {
    return ds::real<EPS>(1) / x;
}

template <auto EPS>
constexpr bool isnan(const ds::real<EPS>& x) noexcept {
    return std::isnan(static_cast<long double>(x.val()));
}

template <auto EPS>
constexpr bool isinf(const ds::real<EPS>& x) noexcept {
    return std::isinf(static_cast<long double>(x.val()));
}

template <auto EPS>
constexpr bool isfinite(const ds::real<EPS>& x) noexcept {
    return std::isfinite(static_cast<long double>(x.val()));
}

template <auto EPS>
constexpr bool iszero(const ds::real<EPS>& x) noexcept {
    return x == ds::real<EPS>(0);
}

template <auto EPS>
constexpr bool isint(const ds::real<EPS>& x) noexcept {
    auto v = x.val();
    return std::isfinite(v) && std::floor(v) == v;
}

template <auto EPS, typename U>
requires std::is_arithmetic_v<std::remove_cvref_t<U>>
constexpr ds::real<EPS> pow(const ds::real<EPS>& base, U exp) {
    return ds::real<EPS>(std::pow(base.val(), exp));
}

template <auto EPS1, auto EPS2>
constexpr ds::real<EPS1> pow(const ds::real<EPS1>& base, const ds::real<EPS2>& exp) {
    return ds::real<EPS1>(std::pow(base.val(), exp.val()));
}

template <auto EPS>
constexpr ds::real<EPS> floor(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::floor(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> ceil(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::ceil(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> round(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::round(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> round(const ds::real<EPS>& x, int k) {
    return ds::real<EPS>(round(x.val(), k));
}

template <auto EPS>
constexpr ds::real<EPS> sqrt(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::sqrt(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> cbrt(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::cbrt(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> exp(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::exp(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> log(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::log(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> log10(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::log10(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> sin(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::sin(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> cos(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::cos(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> tan(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::tan(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> asin(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::asin(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> acos(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::acos(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> atan(const ds::real<EPS>& x) {
    return ds::real<EPS>(std::atan(x.val()));
}

template <auto EPS>
constexpr ds::real<EPS> atan2(const ds::real<EPS>& y, const ds::real<EPS>& x) {
    return ds::real<EPS>(std::atan2(y.val(), x.val()));
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
