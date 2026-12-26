#include <cmath>
#include <iostream>
#include <iomanip>
#include "../../../traits/is_real.hpp"

#ifndef CP_DS_MATH_ARITH_REAL
#define CP_DS_MATH_ARITH_REAL
namespace cp {
namespace ds {

#if __cplusplus >= 202002L
template <auto EPS>
#else
template <long double EPS>
#endif
class real {
public:
    using value_type = std::decay_t<decltype(EPS)>;

    static_assert(std::is_floating_point_v<value_type>, "EPS must be a floating point number");

    constexpr real() noexcept 
        : value(0) {}

    template <typename Tp> 
    constexpr real(const Tp& x) noexcept 
        : value(static_cast<value_type>(x)) {}

    static constexpr value_type eps() noexcept {
        return EPS;
    }

    constexpr value_type val() const noexcept {
        return value;
    }

    explicit constexpr operator value_type() const noexcept {
        return value;
    }
    
    template <typename Tp, typename std::enable_if<std::is_arithmetic<Tp>::value, int>::type = 0>
    explicit constexpr operator Tp() const noexcept {
        return static_cast<Tp>(value);
    }

    static constexpr int precision() noexcept {
        value_type e = eps();
        if (e >= static_cast<value_type>(1.0)) {
            return 0;
        }

        int p = 0;
        while (e < static_cast<value_type>(0.99)) {
            e *= 10;
            ++p;
        }

        return p;
    }

    constexpr real inv() const {
        return real(static_cast<value_type>(1.0)) / *this;
    }

    template <typename Tp>
    constexpr auto pow(const Tp& exp) const noexcept -> typename std::enable_if<std::is_arithmetic<Tp>::value, real>::type {
        if constexpr (std::is_integral_v<Tp>) {
            value_type res = 1;
            value_type base = value;
            Tp e = exp;
            if constexpr (std::is_signed_v<Tp>) {
                if (e < 0) {
                    base = static_cast<value_type>(1) / base;
                    e = -e;
                }
            }
            while (e > 0) {
                if (e & 1) res *= base;
                base *= base;
                e >>= 1;
            }
            return real(res);
        } else {
            return real(std::pow(value, exp));
        }
    }

    constexpr real pow(const real& exp) const noexcept {
        return real(std::pow(value, exp.value));
    }

    constexpr real operator+() const noexcept { 
        return *this; 
    }

    constexpr real operator-() const noexcept {
        return real(-value);
    }

    constexpr real& operator++() noexcept {
        ++value;
        return *this;
    }

    constexpr real operator++(int) noexcept {
        real temp = *this;
        ++(*this);
        return temp;
    }

    constexpr real& operator--() noexcept {
        --value;
        return *this;
    }

    constexpr real operator--(int) noexcept {
        real temp = *this;
        --(*this);
        return temp;
    }

    constexpr real& operator+=(const real& rhs) noexcept {
        value += rhs.value;
        return *this;
    }

    constexpr real& operator-=(const real& rhs) noexcept {
        value -= rhs.value;
        return *this;
    }

    constexpr real& operator*=(const real& rhs) noexcept {
        value *= rhs.value;
        return *this;
    }

    constexpr real& operator/=(const real& rhs) noexcept {
        value /= rhs.value;
        return *this;
    }

    friend constexpr real operator+(real lhs, const real& rhs) noexcept { 
        return lhs += rhs;
    }

    friend constexpr real operator-(real lhs, const real& rhs) noexcept {
        return lhs -= rhs;
    }

    friend constexpr real operator*(real lhs, const real& rhs) noexcept {
        return lhs *= rhs;
    }

    friend constexpr real operator/(real lhs, const real& rhs) noexcept {
        return lhs /= rhs;
    }
    
    friend constexpr bool operator==(const real& lhs, const real& rhs) noexcept {
        auto diff = lhs.value - rhs.value;
        return (diff < 0 ? -diff : diff) <= eps();
    }

    friend constexpr bool operator!=(const real& lhs, const real& rhs) noexcept {
        return !(lhs == rhs);
    }

    friend constexpr bool operator<(const real& lhs, const real& rhs) noexcept {
        return lhs.value < rhs.value - eps();
    }

    friend constexpr bool operator>(const real& lhs, const real& rhs) noexcept {
        return lhs.value > rhs.value + eps();
    }

    friend constexpr bool operator<=(const real& lhs, const real& rhs) noexcept {
        return lhs.value < rhs.value + eps();
    }

    friend constexpr bool operator>=(const real& lhs, const real& rhs) noexcept {
        return lhs.value > rhs.value - eps();
    }

    friend std::ostream& operator<<(std::ostream& os, const real& r) {
        return os << std::fixed << std::setprecision(precision()) << r.value;
    }

    friend std::istream& operator>>(std::istream& is, real& r) {
        value_type x;
        is >> x;
        r.value = x;
        return is;
    }

private:
    value_type value;
};

} // namespace ds

namespace traits {

#if __cplusplus >= 202002L
template <auto EPS>
#else
template <long double EPS>
#endif
inline constexpr bool is_real_v<ds::real<EPS>> = true;

} // namespace traits

} // namespace cp
#endif