#include <compare>
#include <concepts>
#include <iostream>

#ifndef CP_DS_MATH_ALGEBRA_OR_MONOID
#define CP_DS_MATH_ALGEBRA_OR_MONOID

namespace cp {
namespace ds {

template <std::integral Tp = long long>
class or_monoid {
public:
    using value_type = Tp;

    static constexpr value_type e() noexcept {
        return 0;
    }

    constexpr or_monoid() noexcept : value(e()) {}

    constexpr or_monoid(value_type x) noexcept : value(x) {}

    constexpr value_type val() const noexcept {
        return value;
    }

    explicit constexpr operator value_type() const noexcept {
        return value;
    }

    constexpr or_monoid& operator+=(const or_monoid& rhs) noexcept {
        value |= rhs.value;
        return *this;
    }

    friend constexpr or_monoid operator+(or_monoid lhs, const or_monoid& rhs) noexcept {
        return lhs += rhs;
    }

    friend constexpr auto operator<=>(const or_monoid&, const or_monoid&) noexcept = default;

    friend std::ostream& operator<<(std::ostream& os, const or_monoid& x) {
        return os << x.value;
    }

    friend std::istream& operator>>(std::istream& is, or_monoid& x) {
        return is >> x.value;
    }

private:
    value_type value;
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_ALGEBRA_OR_MONOID