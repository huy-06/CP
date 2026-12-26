#include <compare>
#include <concepts>
#include <iostream>

#ifndef CP_DS_MATH_ALGEBRA_XOR_MONOID
#define CP_DS_MATH_ALGEBRA_XOR_MONOID

namespace cp {
namespace ds {

template <std::integral Tp = long long>
class xor_monoid {
public:
    using value_type = Tp;

    static constexpr value_type e() noexcept {
        return 0;
    }

    constexpr xor_monoid() noexcept : value(e()) {}

    constexpr xor_monoid(value_type x) noexcept : value(x) {}

    constexpr value_type val() const noexcept {
        return value;
    }

    explicit constexpr operator value_type() const noexcept {
        return value;
    }

    constexpr xor_monoid operator+() const noexcept {
        return *this;
    }

    constexpr xor_monoid operator-() const noexcept {
        return *this;
    }

    constexpr xor_monoid& operator+=(const xor_monoid& rhs) noexcept {
        value ^= rhs.value;
        return *this;
    }

    constexpr xor_monoid& operator-=(const xor_monoid& rhs) noexcept {
        value ^= rhs.value;
        return *this;
    }

    friend constexpr xor_monoid operator+(xor_monoid lhs, const xor_monoid& rhs) noexcept {
        return lhs += rhs;
    }

    friend constexpr xor_monoid operator-(xor_monoid lhs, const xor_monoid& rhs) noexcept {
        return lhs -= rhs;
    }

    friend constexpr auto operator<=>(const xor_monoid&, const xor_monoid&) noexcept = default;

    friend std::ostream& operator<<(std::ostream& os, const xor_monoid& x) {
        return os << x.value;
    }

    friend std::istream& operator>>(std::istream& is, xor_monoid& x) {
        return is >> x.value;
    }

private:
    value_type value;
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_ALGEBRA_XOR_MONOID