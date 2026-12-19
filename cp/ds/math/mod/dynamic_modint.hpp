#include <iostream>
#include <tuple>
#include <cassert>
#include "../../../traits/is_modint.hpp"
#include "../../../alg/math/mod/pow_mod.hpp"
#include "../../../alg/math/mod/mod_inverse.hpp"

#ifndef CP_DS_MATH_MOD_DYNAMIC_MODINT
#define CP_DS_MATH_MOD_DYNAMIC_MODINT
namespace cp {
namespace ds {

template <typename Tp, int Id>
class dynamic_modint {
public:
    using value_type = std::make_unsigned_t<Tp>;

    dynamic_modint() noexcept : value(0) {}

    template <typename U>
    dynamic_modint(U x) {
        value = alg::math::safe_mod(x, mod());
    }

    template <typename U>
    static void set_mod(const U& m) { 
        assert(m > 0);
        modular = static_cast<value_type>(m);
    }

    static value_type mod() noexcept {
        return modular;
    }

    value_type val() const noexcept {
        return value;
    }

    explicit operator value_type() const noexcept {
        return value;
    }

    template<typename Int>
    dynamic_modint pow(Int k) const noexcept {
        return alg::math::pow_mod(value, k, mod());
    }

    dynamic_modint inv() const noexcept {
        value_type g, inv;
        std::tie(g, inv) = alg::math::mod_inverse(value, mod());
        assert(g == 1);
        return dynamic_modint(inv);
    }

    dynamic_modint operator+() const noexcept {
        return *this;
    }

    dynamic_modint operator-() const noexcept {
        return dynamic_modint(value ? mod() - value : 0);
    }

    dynamic_modint& operator+=(const dynamic_modint& rhs) noexcept {
        value += rhs.val();
        if (value >= mod()) value -= mod();
        return *this;
    }

    dynamic_modint& operator-=(const dynamic_modint& rhs) noexcept {
        value = value >= rhs.val() ? value - rhs.val() : value + mod() - rhs.val();
        return *this;
    }

    dynamic_modint& operator*=(const dynamic_modint& rhs) noexcept {
        value = alg::math::safe_mul(value, rhs.val(), mod());
        return *this;
    }

    dynamic_modint& operator/=(const dynamic_modint& rhs) noexcept {
        return *this *= rhs.inv();
    }

    dynamic_modint& operator++() noexcept {
        return *this += 1;
    }

    dynamic_modint& operator--() noexcept {
        return *this -= 1;
    }

    dynamic_modint operator++(int) noexcept {
        dynamic_modint res = *this;
        ++*this;
        return res;
    }

    dynamic_modint operator--(int) noexcept {
        dynamic_modint res = *this;
        --*this;
        return res;
    }

    friend dynamic_modint operator+(dynamic_modint lhs, const dynamic_modint& rhs) noexcept {
        return lhs += rhs;
    }

    friend dynamic_modint operator-(dynamic_modint lhs, const dynamic_modint& rhs) noexcept {
        return lhs -= rhs;
    }

    friend dynamic_modint operator*(dynamic_modint lhs, const dynamic_modint& rhs) noexcept {
        return lhs *= rhs;
    }

    friend dynamic_modint operator/(dynamic_modint lhs, const dynamic_modint& rhs) noexcept {
        return lhs /= rhs;
    }

    friend std::ostream& operator<<(std::ostream& os, const dynamic_modint& m) {
        return os << m.value;
    }

    friend std::istream& operator>>(std::istream& is, dynamic_modint& m) {
        long long x;
        is >> x;
        m = x;
        return is;
    }

    friend bool operator==(const dynamic_modint& lhs, const dynamic_modint& rhs) noexcept {
        return lhs.val() == rhs.val();
    }

    friend bool operator!=(const dynamic_modint& lhs, const dynamic_modint& rhs) noexcept {
        return lhs.val() != rhs.val();
    }

private:
    value_type value;
    static inline value_type modular;
};

} // namespace ds

namespace traits {

template <typename Tp, int Id>
inline constexpr bool is_modint_v<ds::dynamic_modint<Tp, Id>> = true;

} // namespace traits

} // namespace cp
#endif