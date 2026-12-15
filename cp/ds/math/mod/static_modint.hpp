#include <cassert>
#include <iostream>
#include <tuple>
#include "is_modint.hpp"
#include "../../../init/constexpr.hpp"
#include "../../../alg/math/mod/mod_inverse.hpp"
#include "../../../alg/math/num/is_prime.hpp"

#ifndef CP_DS_MATH_MOD_STATIC_MODINT
#define CP_DS_MATH_MOD_STATIC_MODINT
namespace cp {
namespace ds {

template <unsigned long long MOD>
class static_modint {
public:
    static_assert(MOD > 0, "MOD must be positive");

    using value_type = typename std::conditional<(MOD <= 4294967295ULL), unsigned int, unsigned long long>::type;

    constexpr static_modint() noexcept : value(0) {}

    template <typename Tp>
    constexpr static_modint(Tp x) noexcept : value(alg::math::safe_mod(x, mod())) {}

    static constexpr value_type mod() noexcept {
        return static_cast<value_type>(MOD);
    }

    constexpr value_type val() const noexcept {
        return value;
    }

    explicit constexpr operator value_type() const noexcept {
        return value;
    }

    template <typename Int>
    constexpr static_modint pow(Int k) const noexcept {
        return alg::math::pow_mod(value, k, mod());
    }

    constexpr static_modint inv() const noexcept {
        return alg::math::is_prime(MOD) ? pow(MOD - 2) : 
               static_modint(alg::math::mod_inverse(value, mod()).second);
    }

    constexpr static_modint operator+() const noexcept {
        return *this;
    }

    constexpr static_modint operator-() const noexcept {
        return static_modint(value ? mod() - value : 0);
    }

    cp_constexpr static_modint& operator+=(const static_modint& rhs) noexcept {
        value += rhs.val();
        if (value >= mod()) value -= mod();
        return *this;
    }
    
    cp_constexpr static_modint& operator-=(const static_modint& rhs) noexcept {
        value = value >= rhs.val() ? value - rhs.val() : value + mod() - rhs.val();
        return *this;
    }
    
    cp_constexpr static_modint& operator*=(const static_modint& rhs) noexcept {
        value = alg::math::safe_mul(value, rhs.val(), mod());
        return *this;
    }
    
    cp_constexpr static_modint& operator/=(const static_modint& rhs) noexcept {
        return *this *= rhs.inv();
    }

    cp_constexpr static_modint& operator++() noexcept {
        return *this += 1;
    }

    cp_constexpr static_modint& operator--() noexcept {
        return *this -= 1;
    }

    cp_constexpr static_modint operator++(int) noexcept {
        static_modint res = *this;
        ++*this;
        return res;
    }

    cp_constexpr static_modint operator--(int) noexcept {
        static_modint res = *this;
        --*this;
        return res;
    }

    friend cp_constexpr static_modint operator+(static_modint lhs, const static_modint& rhs) noexcept {
        return lhs += rhs;
    }

    friend cp_constexpr static_modint operator-(static_modint lhs, const static_modint& rhs) noexcept {
        return lhs -= rhs;
    }

    friend cp_constexpr static_modint operator*(static_modint lhs, const static_modint& rhs) noexcept {
        return lhs *= rhs;
    }

    friend cp_constexpr static_modint operator/(static_modint lhs, const static_modint& rhs) noexcept {
        return lhs /= rhs;
    }

    friend std::ostream& operator<<(std::ostream& os, const static_modint& m) {
        return os << m.val();
    }

    friend std::istream& operator>>(std::istream& is, static_modint& m) {
        long long x;
        is >> x;
        m = x;
        return is;
    }

    friend constexpr bool operator==(const static_modint& lhs, const static_modint& rhs) noexcept {
        return lhs.val() == rhs.val();
    }

    friend constexpr bool operator!=(const static_modint& lhs, const static_modint& rhs) noexcept {
        return lhs.val() != rhs.val();
    }

    friend constexpr bool operator<(const static_modint& lhs, const static_modint& rhs) noexcept {
        return lhs.val() < rhs.val();
    }

    friend constexpr bool operator>(const static_modint& lhs, const static_modint& rhs) noexcept {
        return lhs.val() > rhs.val();
    }
    friend constexpr bool operator<=(const static_modint& lhs, const static_modint& rhs) noexcept {
        return lhs.val() <= rhs.val();
    }

    friend constexpr bool operator>=(const static_modint& lhs, const static_modint& rhs) noexcept {
        return lhs.val() >= rhs.val();
    }

private:
    value_type value;
};

using mint998244353  = ds::static_modint<998244353>;
using mint1000000007 = ds::static_modint<1000000007>;

template <unsigned long long MOD>
inline constexpr bool is_modint_v<static_modint<MOD>> = true;

} // namespace ds
} // namespace cp
#endif