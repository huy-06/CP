#include "../builtin/root.hpp"
#include "../../../../ds/math/arith/fraction.hpp"

#ifndef CP_ALG_MATH_ARITH_TYPES_FRACTION
#define CP_ALG_MATH_ARITH_TYPES_FRACTION
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
constexpr ds::fraction<Tp> abs(const ds::fraction<Tp>& x) {
    return x.abs();
}

template <typename Tp>
constexpr ds::fraction<Tp> uabs(const ds::fraction<Tp>& x) {
    return x.abs();
}

template <typename Tp>
constexpr int sign(const ds::fraction<Tp>& x) noexcept {
    if (x.num() == Tp(0)) {
        return 0;
    }
    if constexpr (traits::is_signed_int_like_v<Tp>) {
        return is_negative(x.num()) ? -1 : 1;
    } else {
        return 1;
    }
}

template <typename Tp>
constexpr ds::fraction<Tp> inv(const ds::fraction<Tp>& x) {
    return x.inv();
}

template <typename Tp>
constexpr bool isnan(const ds::fraction<Tp>& x) noexcept {
    return x.den() == Tp(0) && x.num() == Tp(0);
}

template <typename Tp>
constexpr bool isinf(const ds::fraction<Tp>& x) noexcept {
    return x.den() == Tp(0) && x.num() != Tp(0);
}

template <typename Tp>
constexpr bool isfinite(const ds::fraction<Tp>& x) noexcept {
    return x.den() != Tp(0);
}

template <typename Tp>
constexpr bool iszero(const ds::fraction<Tp>& x) noexcept {
    return x.den() != Tp(0) && x.num() == Tp(0);
}

template <typename Tp>
constexpr bool isint(const ds::fraction<Tp>& x) noexcept {
    return x.den() == Tp(1);
}

template <typename Tp, typename Exp>
requires std::is_integral_v<std::remove_cvref_t<Exp>>
constexpr ds::fraction<Tp> pow(ds::fraction<Tp> base, Exp exp) {
    return base.pow(exp);
}

template <typename T1, typename T2>
constexpr ds::fraction<T1> pow(const ds::fraction<T1>& base, const ds::fraction<T2>& exp) {
    if (isnan(base) || isnan(exp)) {
        return ds::fraction<T1>::nan();
    }
    if (iszero(exp)) {
        return ds::fraction<T1>(1);
    }
    return ds::fraction<T1>::from_float(std::pow(static_cast<long double>(base), static_cast<long double>(exp)));
}

template <typename Tp>
constexpr ds::fraction<Tp> floor(const ds::fraction<Tp>& x) {
    if (x.den() == Tp(0)) {
        return x;
    }

    Tp q = x.num() / x.den();
    if constexpr (traits::is_signed_int_like_v<Tp>) {
        Tp r = x.num() - q * x.den();
        if (is_negative(r)) {
            q -= Tp(1);
        }
    }
    return ds::fraction<Tp>(q);
}

template <typename Tp>
constexpr ds::fraction<Tp> ceil(const ds::fraction<Tp>& x) {
    if (x.den() == Tp(0)) {
        return x;
    }

    Tp q = x.num() / x.den();
    Tp r = x.num() - q * x.den();
    if (r != Tp(0) && !is_negative(r)) {
        q += Tp(1);
    }
    return ds::fraction<Tp>(q);
}

template <typename Tp>
constexpr ds::fraction<Tp> round(const ds::fraction<Tp>& x) {
    if (x.den() == Tp(0)) {
        return x;
    }

    bool neg = false;
    Tp q = x.num() / x.den();
    Tp r = x.num() - q * x.den();

    if constexpr (traits::is_signed_int_like_v<Tp>) {
        neg = is_negative(x.num());
        if (neg) {
            q = negate(q);
            r = negate(r);
        }
    }

    if (r >= x.den() - r) {
        q += Tp(1);
    }

    if constexpr (traits::is_signed_int_like_v<Tp>) {
        return ds::fraction<Tp>(neg ? negate(q) : q);
    } else {
        return ds::fraction<Tp>(q);
    }
}

template <typename Tp>
constexpr ds::fraction<Tp> round(const ds::fraction<Tp>& x, int k) {
    if (k == 0) {
        return round(x);
    }

    auto scale = pow(ds::fraction<Tp>(10), abs(k));
    return k > 0 ? round(x * scale) / scale : round(x / scale) * scale;
}

template <typename Tp>
constexpr ds::fraction<Tp> sqrt(const ds::fraction<Tp>& x) {
    if (isnan(x)) {
        return ds::fraction<Tp>::nan();
    }

    if constexpr (traits::is_signed_int_like_v<Tp>) {
        if (is_negative(x.num())) {
            return ds::fraction<Tp>::nan();
        }
    }

    if (x.num() == Tp(0) || x.den() == Tp(0)) {
        return x;
    }

    auto sn = isqrt(x.num());
    auto sd = isqrt(x.den());

    if (sn * sn == x.num() && sd * sd == x.den()) {
        return ds::fraction<Tp>(sn, sd);
    }

    return ds::fraction<Tp>::from_float(std::sqrt(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> cbrt(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::cbrt(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> exp(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::exp(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> log(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::log(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> log10(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::log10(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> sin(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::sin(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> cos(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::cos(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> tan(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::tan(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> asin(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::asin(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> acos(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::acos(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> atan(const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::atan(static_cast<long double>(x)));
}

template <typename Tp>
constexpr ds::fraction<Tp> atan2(const ds::fraction<Tp>& y, const ds::fraction<Tp>& x) {
    return ds::fraction<Tp>::from_float(std::atan2(static_cast<long double>(y), static_cast<long double>(x)));
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
