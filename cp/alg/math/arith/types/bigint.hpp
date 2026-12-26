#include <cmath>
#include "../../../../ds/math/arith/bigint.hpp"

#ifndef CP_ALG_MATH_ARITH_TYPES_BIGINT
#define CP_ALG_MATH_ARITH_TYPES_BIGINT
namespace cp {
namespace alg {
namespace math {

constexpr ds::bigint abs(const ds::bigint& x) {
    return (x.sign() < 0) ? -x : x;
}

constexpr ds::bigint uabs(const ds::bigint& x) {
    return abs(x);
}

constexpr int sign(const ds::bigint& x) noexcept {
    return x.sign();
}

constexpr bool iszero(const ds::bigint& x) noexcept {
    return x.sign() == 0;
}

constexpr bool is_negative(const ds::bigint& x) noexcept {
    return x.sign() < 0;
}

inline ds::bigint negate(const ds::bigint& x) {
    return -x;
}

constexpr bool isnan(const ds::bigint&) noexcept {
    return false;
}

constexpr bool isinf(const ds::bigint&) noexcept {
    return false;
}

constexpr bool isfinite(const ds::bigint&) noexcept {
    return true;
}

constexpr bool isint(const ds::bigint&) noexcept {
    return true;
}

inline ds::bigint round(const ds::bigint& x) {
    return x;
}

inline ds::bigint round(const ds::bigint& x, int k) {
    if (k >= 0 || x.sign() == 0) {
        return x;
    }

    ds::bigint ux = abs(x);
    for (int i = 0; i < -k - 1; ++i) {
        ux /= 10;
        if (ux.sign() == 0) {
            return ds::bigint(0);
        }
    }

    int rem = ux % 10;

    ux /= 10;
    if (rem >= 5) {
        ++ux;
    }

    if (ux.sign() == 0) {
        return ds::bigint(0);
    }

    for (int i = 0; i < -k; ++i) {
        ux *= 10;
    }
    return (x.sign() < 0) ? -ux : ux;
}

template <typename Int>
requires traits::is_integral<std::remove_cvref_t<Int>>::value
inline ds::bigint pow(const ds::bigint& base, Int exp) {
    return base.pow(exp);
}

inline ds::bigint sqrt(const ds::bigint& x) {
    if (x.sign() == 0) {
        return ds::bigint(0);
    }
    if (x.sign() < 0) {
        throw std::runtime_error("Square root of negative number");
    }

    const auto& d = x.val();
    int n = static_cast<int>(d.size());
    if (n == 1) {
        return ds::bigint(static_cast<long long>(std::sqrt(static_cast<double>(d[0]))));
    }

    int k = n / 2;
    std::vector<int> g;
    if (n % 2 == 1) {
        long long top = static_cast<long long>(std::sqrt(static_cast<double>(d.back()))) + 1;
        if (top >= ds::bigint::base) {
            g.assign(k + 2, 0);
            g.back() = 1;
        } else {
            g.assign(k + 1, 0);
            g.back() = static_cast<int>(top);
        }
    } else {
        double top_val = (static_cast<double>(d.back()) + 1.0) * ds::bigint::base;
        long long top = static_cast<long long>(std::sqrt(top_val)) + 1;

        if (top >= ds::bigint::base) {
            g.assign(k + 1, 0);
            g.back() = 1;
        } else {
            g.assign(k, 0);
            g.back() = static_cast<int>(top);
        }
    }

    ds::bigint cur = ds::bigint::raw(1, std::move(g));
    ds::bigint nxt = (cur + x / cur) / 2;
    
    while (nxt < cur) {
        cur = std::move(nxt);
        nxt = (cur + x / cur) / 2;
    }
    return cur;
}

inline ds::bigint isqrt(const ds::bigint& n) {
    if (n <= ds::bigint(1)) {
        return n < ds::bigint(0) ? ds::bigint(0) : n;
    }
    return sqrt(n);
}

inline long double to_long_double(const ds::bigint& x) {
    return std::stold(x.to_string());
}

inline std::string to_string(const ds::bigint& x) {
    return x.to_string();
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
