#include <compare>
#include <iostream>
#include <limits>

#ifndef CP_DS_MATH_ALGEBRA_MIN_MONOID
#define CP_DS_MATH_ALGEBRA_MIN_MONOID

namespace cp {
namespace ds {

template <typename Tp = long long>
class min_monoid {
public:
    using value_type = Tp;

    static constexpr value_type e() noexcept {
        if constexpr (std::numeric_limits<value_type>::has_infinity) {
            return std::numeric_limits<value_type>::infinity();
        } else {
            return std::numeric_limits<value_type>::max();
        }
    }

    constexpr min_monoid() noexcept : value(e()) {}

    constexpr min_monoid(const value_type& x) noexcept : value(x) {}

    constexpr value_type val() const noexcept {
        return value;
    }

    explicit constexpr operator value_type() const noexcept {
        return value;
    }

    constexpr min_monoid& operator+=(const min_monoid& rhs) noexcept {
        if (rhs.value < value) value = rhs.value;
        return *this;
    }

    friend constexpr min_monoid operator+(min_monoid lhs, const min_monoid& rhs) noexcept {
        return lhs += rhs;
    }

    friend constexpr auto operator<=>(const min_monoid&, const min_monoid&) noexcept = default;

    friend std::ostream& operator<<(std::ostream& os, const min_monoid& x) {
        return os << x.value;
    }

    friend std::istream& operator>>(std::istream& is, min_monoid& x) {
        return is >> x.value;
    }

private:
    value_type value;
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_ALGEBRA_MIN_MONOID