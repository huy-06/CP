#include <utility>

#include "../../bit/countr_zero.hpp"
#include "../arith/builtin/arith.hpp"

#ifndef CP_ALG_MATH_NUM_EUCLID
#define CP_ALG_MATH_NUM_EUCLID
namespace cp {
namespace internal {

template <typename UInt>
constexpr UInt binary_gcd(UInt u, UInt v) noexcept {
    if (u == 0) {
        return v;
    }
    if (v == 0) {
        return u;
    }

    int shift = alg::bit::countr_zero(u | v);
    u >>= alg::bit::countr_zero(u);
    do {
        v >>= alg::bit::countr_zero(v);
        if (u > v) {
            std::swap(u, v);
        }
        v -= u;
    } while (v != 0);

    return u << shift;
}

} // namespace internal

namespace alg {
namespace math {

template <typename Tp>
constexpr Tp gcd(Tp a, Tp b) {
    if constexpr (traits::is_integral<Tp>::value) {
        return static_cast<Tp>(internal::binary_gcd(uabs(a), uabs(b)));
    } else {
        auto ua = uabs(a);
        auto ub = uabs(b);
        while (ub != decltype(ub)(0)) {
            ua %= ub;
            std::swap(ua, ub);
        }
        return static_cast<Tp>(ua);
    }
}

template <typename Tp>
constexpr Tp lcm(Tp a, Tp b) {
    if (a == Tp(0) || b == Tp(0)) {
        return static_cast<Tp>(0);
    }
    if constexpr (traits::is_integral<Tp>::value) {
        auto ua = uabs(a);
        auto ub = uabs(b);
        return static_cast<Tp>((ua / internal::binary_gcd(ua, ub)) * ub);
    } else {
        return static_cast<Tp>(uabs((a / gcd(a, b)) * b));
    }
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
