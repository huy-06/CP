#include <cmath>
#include "../../../../ds/math/arith/float128.hpp"

#ifndef CP_ALG_MATH_ARITH_TYPES_FLOAT128
#define CP_ALG_MATH_ARITH_TYPES_FLOAT128
namespace cp {
namespace alg {
namespace math {

constexpr ds::float128 abs(const ds::float128& x) noexcept {
    return (x < ds::float128(0)) ? -x : x;
}

constexpr ds::float128 uabs(const ds::float128& x) noexcept {
    return abs(x);
}

constexpr int sign(const ds::float128& x) noexcept {
    if (x > ds::float128(0)) {
        return 1;
    }
    if (x < ds::float128(0)) {
        return -1;
    }
    return 0;
}

constexpr ds::float128 inv(const ds::float128& x) {
    return ds::float128(1) / x;
}

constexpr bool isnan(const ds::float128& x) noexcept {
    return std::isnan(static_cast<long double>(x.val()));
}

constexpr bool isinf(const ds::float128& x) noexcept {
    return std::isinf(static_cast<long double>(x.val()));
}

constexpr bool isfinite(const ds::float128& x) noexcept {
    return std::isfinite(static_cast<long double>(x.val()));
}

constexpr bool iszero(const ds::float128& x) noexcept {
    return x == ds::float128(0);
}

constexpr ds::float128 floor(const ds::float128& x) {
    auto v = x.val();
    if (v != v || (v - v != 0)) {
        return x;
    }
#ifdef __SIZEOF_INT128__
    if (v >= 1e35 || v <= -1e35) {
        return x;
    }
    __int128 int_part = static_cast<__int128>(v);
#else
    if (v >= 9e18 || v <= -9e18) {
        return x;
    }
    long long int_part = static_cast<long long>(v);
#endif
    if (v < static_cast<decltype(v)>(int_part)) {
        return ds::float128(int_part - 1);
    }
    return ds::float128(int_part);
}

constexpr ds::float128 ceil(const ds::float128& x) {
    auto v = x.val();
    if (v != v || (v - v != 0)) {
        return x;
    }
#ifdef __SIZEOF_INT128__
    if (v >= 1e35 || v <= -1e35) {
        return x;
    }
    __int128 int_part = static_cast<__int128>(v);
#else
    if (v >= 9e18 || v <= -9e18) {
        return x;
    }
    long long int_part = static_cast<long long>(v);
#endif
    if (v > static_cast<decltype(v)>(int_part)) {
        return ds::float128(int_part + 1);
    }
    return ds::float128(int_part);
}

constexpr ds::float128 round(const ds::float128& x) {
    auto v = x.val();
    if (v != v || (v - v != 0)) {
        return x;
    }
#ifdef __SIZEOF_INT128__
    if (v >= 1e35 || v <= -1e35) {
        return x;
    }
    __int128 int_part = static_cast<__int128>(v);
#else
    if (v >= 9e18 || v <= -9e18) {
        return x;
    }
    long long int_part = static_cast<long long>(v);
#endif
    auto frac = v - static_cast<decltype(v)>(int_part);
    if (frac >= 0.5) {
        return ds::float128(int_part + 1);
    }
    if (frac <= -0.5) {
        return ds::float128(int_part - 1);
    }
    return ds::float128(int_part);
}

constexpr ds::float128 round(const ds::float128& x, int k) {
    if (k == 0) {
        return round(x);
    }

    auto v = x.val();
    if (v != v || (v - v != 0) || v == 0) {
        return x;
    }

    ds::float128 scale(1);
    int p = std::abs(k);
    ds::float128 base(10);

    while (p > 0) {
        if (p & 1) {
            scale *= base;
        }
        base *= base;
        p >>= 1;
    }

    if (scale - scale != ds::float128(0)) {
        return k > 0 ? x : ds::float128(0);
    }

    if (k > 0 && ((x * scale) - (x * scale) != ds::float128(0))) {
        return x;
    }

    return k > 0 ? round(x * scale) / scale : round(x / scale) * scale;
}

constexpr ds::float128 sqrt(const ds::float128& x) {
    using raw_t = std::decay_t<decltype(x.val())>;
    if (x.val() < 0.0) {
        return ds::float128(-1.0);
    }
    if (x.val() == 0.0) {
        return ds::float128(0.0);
    }

    raw_t val = x.val();
    raw_t guess = static_cast<double>(val) > 0 ? __builtin_sqrt(static_cast<double>(val)) : 1.0;
    
    for (int i = 0; i < 10; ++i) {
        guess = 0.5 * (guess + val / guess);
    }
    return ds::float128(guess);
}

inline std::string to_string(const ds::float128& x, int precision = 6) {
    return x.to_string(precision);
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
