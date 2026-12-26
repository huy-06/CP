#include <compare>
#include <concepts>
#include <iostream>
#include <numeric>
#include "../../../alg/math/num/euclid.hpp"

#ifndef CP_DS_MATH_ALGEBRA_GCD_MONOID
#define CP_DS_MATH_ALGEBRA_GCD_MONOID

namespace cp {
namespace ds {

template <std::integral Tp = long long>
    requires (!std::same_as<Tp, bool>)
class gcd_monoid {
public:
    using value_type = Tp;

    static constexpr value_type e() noexcept {
        return 0;
    }

    constexpr gcd_monoid() noexcept : value(e()) {}

    constexpr gcd_monoid(value_type x) noexcept : value(x) {}

    constexpr value_type val() const noexcept {
        return value;
    }

    explicit constexpr operator value_type() const noexcept {
        return value;
    }

    constexpr gcd_monoid& operator+=(const gcd_monoid& rhs) noexcept {
        value = alg::math::gcd(value, rhs.value);
        return *this;
    }

    friend constexpr gcd_monoid operator+(gcd_monoid lhs, const gcd_monoid& rhs) noexcept {
        return lhs += rhs;
    }

    friend constexpr auto operator<=>(const gcd_monoid&, const gcd_monoid&) noexcept = default;

    friend std::ostream& operator<<(std::ostream& os, const gcd_monoid& x) {
        return os << x.value;
    }

    friend std::istream& operator>>(std::istream& is, gcd_monoid& x) {
        return is >> x.value;
    }

private:
    value_type value;
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_ALGEBRA_GCD_MONOID