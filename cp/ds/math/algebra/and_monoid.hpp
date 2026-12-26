#include <compare>
#include <concepts>
#include <iostream>

#ifndef CP_DS_MATH_ALGEBRA_AND_MONOID
#define CP_DS_MATH_ALGEBRA_AND_MONOID

namespace cp {
namespace ds {

template <std::integral Tp = long long>
class and_monoid {
public:
    using value_type = Tp;

    static constexpr value_type e() noexcept {
        return static_cast<value_type>(~value_type{0});
    }

    constexpr and_monoid() noexcept : value(e()) {}

    constexpr and_monoid(value_type x) noexcept : value(x) {}

    constexpr value_type val() const noexcept { 
        return value;
    }

    explicit constexpr operator value_type() const noexcept {
        return value;
    }

    constexpr and_monoid& operator+=(const and_monoid& rhs) noexcept {
        value &= rhs.value;
        return *this;
    }

    friend constexpr and_monoid operator+(and_monoid lhs, const and_monoid& rhs) noexcept {
        return lhs += rhs;
    }

    friend constexpr auto operator<=>(const and_monoid&, const and_monoid&) noexcept = default;

    friend std::ostream& operator<<(std::ostream& os, const and_monoid& x) {
        return os << x.value;
    }

    friend std::istream& operator>>(std::istream& is, and_monoid& x) {
        return is >> x.value;
    }

private:
    value_type value;
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_ALGEBRA_AND_MONOID