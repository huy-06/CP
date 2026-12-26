#include <compare>
#include <iostream>
#include <limits>

#ifndef CP_DS_MATH_ALGEBRA_MAX_MONOID
#define CP_DS_MATH_ALGEBRA_MAX_MONOID

namespace cp {
namespace ds {

template <typename Tp = long long>
class max_monoid {
public:
    using value_type = Tp;

    static constexpr value_type e() noexcept {
        if constexpr (std::numeric_limits<value_type>::has_infinity) {
            return -std::numeric_limits<value_type>::infinity();
        } else {
            return std::numeric_limits<value_type>::lowest();
        }
    }

    constexpr max_monoid() noexcept : value(e()) {}

    constexpr max_monoid(const value_type& x) noexcept : value(x) {}

    constexpr value_type val() const noexcept {
        return value;
    }

    explicit constexpr operator value_type() const noexcept {
        return value;
    }

    constexpr max_monoid& operator+=(const max_monoid& rhs) noexcept {
        if (rhs.value > value) value = rhs.value;
        return *this;
    }

    friend constexpr max_monoid operator+(max_monoid lhs, const max_monoid& rhs) noexcept {
        return lhs += rhs;
    }

    friend constexpr auto operator<=>(const max_monoid&, const max_monoid&) noexcept = default;

    friend std::ostream& operator<<(std::ostream& os, const max_monoid& x) {
        return os << x.value;
    }

    friend std::istream& operator>>(std::istream& is, max_monoid& x) {
        return is >> x.value;
    }

private:
    value_type value;
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_ALGEBRA_MAX_MONOID