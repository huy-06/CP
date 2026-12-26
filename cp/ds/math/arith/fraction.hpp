#include <cmath>
#include <compare>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>

#include "../../../alg/math/arith/builtin/arith.hpp"
#include "../../../alg/math/arith/builtin/classify.hpp"
#include "../../../alg/math/arith/builtin/utils.hpp"
#include "../../../alg/math/arith/tools/div_to_decimal.hpp"
#include "../../../alg/math/num/continued_fraction.hpp"
#include "../../../alg/math/num/euclid.hpp"
#include "../../../traits/is_bigint.hpp"
#include "../../../traits/is_float128.hpp"
#include "../../../traits/is_fraction.hpp"
#include "../../../traits/is_int128.hpp"

#ifndef CP_DS_MATH_ARITH_FRACTION
#define CP_DS_MATH_ARITH_FRACTION

namespace cp {
namespace internal {

template <typename Tp>
inline constexpr bool is_fraction_int_v =
    !std::same_as<std::remove_cvref_t<Tp>, bool> &&
    (traits::is_integral<std::remove_cvref_t<Tp>>::value ||
     traits::is_int128_v<std::remove_cvref_t<Tp>> ||
     traits::is_uint128_v<std::remove_cvref_t<Tp>> ||
     traits::is_bigint_v<std::remove_cvref_t<Tp>>);

template <typename Tp>
inline constexpr bool is_fraction_float_v =
    std::is_floating_point_v<std::remove_cvref_t<Tp>> ||
    traits::is_float128_v<std::remove_cvref_t<Tp>>
#ifdef __SIZEOF_FLOAT128__
    || std::is_same_v<std::remove_cvref_t<Tp>, __float128>
#endif
    ;

template <typename Tp>
constexpr Tp default_max_den() {
    if constexpr (traits::is_bigint_v<Tp> || sizeof(Tp) > 8) {
        return static_cast<Tp>(1000000000000000LL);
    } else if constexpr (sizeof(Tp) <= 2) {
        return static_cast<Tp>(100);
    } else if constexpr (sizeof(Tp) <= 4) {
        return static_cast<Tp>(30000);
    } else {
        return static_cast<Tp>(1000000000LL);
    }
}

} // namespace internal

namespace ds {

/**
 * @brief Lớp phân số tối giản `x / y`, thay thế số thực với hỗ trợ `inf`, `-inf`, `nan`.
 * @tparam Tp Kiểu số nguyên lưu tử và mẫu (mặc định `long long`, hỗ trợ `__int128`, `int128`, `bigint`).
 */
template <typename Tp = long long>
class fraction {
    static_assert(internal::is_fraction_int_v<Tp>, "fraction<Tp> requires an integer-like type");

public:
    using value_type = Tp;

    constexpr fraction() noexcept : x(0), y(1) {}

    template <typename U>
    requires (internal::is_fraction_int_v<U> && std::is_constructible_v<Tp, const U&>)
    constexpr fraction(const U& n) : x(static_cast<Tp>(n)), y(1) {}

    constexpr fraction(const Tp& n, const Tp& d) : x(n), y(d) {
        normalize();
    }

    template <typename N, typename D>
    requires (internal::is_fraction_int_v<N> && internal::is_fraction_int_v<D> &&
              std::is_constructible_v<Tp, const N&> && std::is_constructible_v<Tp, const D&> &&
              !(std::same_as<std::remove_cvref_t<N>, Tp> && std::same_as<std::remove_cvref_t<D>, Tp>))
    constexpr fraction(const N& n, const D& d) : x(static_cast<Tp>(n)), y(static_cast<Tp>(d)) {
        normalize();
    }

    template <typename U>
    requires (internal::is_fraction_int_v<U> && !std::same_as<std::remove_cvref_t<U>, Tp> &&
              std::is_constructible_v<Tp, const U&>)
    constexpr explicit fraction(const fraction<U>& other)
        : x(static_cast<Tp>(other.num())), y(static_cast<Tp>(other.den())) {
        normalize();
    }

    template <typename F>
    requires internal::is_fraction_float_v<F>
    explicit(traits::is_float128_v<std::remove_cvref_t<F>>)
    fraction(const F& value, const Tp& max_den = default_max_den()) {
        *this = from_float(value, max_den);
    }

    static constexpr Tp default_max_den() {
        return internal::default_max_den<Tp>();
    }

    static constexpr fraction nan() noexcept {
        return raw(Tp(0), Tp(0));
    }

    static constexpr fraction inf(bool negative = false) noexcept {
        return raw(negative ? Tp(-1) : Tp(1), Tp(0));
    }

    template <typename F>
    requires internal::is_fraction_float_v<F>
    static fraction from_float(const F& value, const Tp& max_den = default_max_den()) {
        long double v = alg::math::to_long_double(value);
        if (std::isnan(v)) {
            return nan();
        }
        if (std::isinf(v)) {
            return inf(v < 0);
        }
        if (v == 0) {
            return fraction();
        }

        bool is_neg = v < 0;
        if (is_neg) {
            v = -v;
        }

        constexpr bool has_bound = !traits::is_bigint_v<Tp>;
        Tp bound = has_bound ? alg::math::max_positive<Tp>() : Tp(0);
        if (has_bound && v > alg::math::to_long_double(bound)) {
            return inf(is_neg);
        }

        Tp mden = (max_den < Tp(1)) ? Tp(1) : max_den;
        auto from_ld = [](long double a) -> Tp {
            if constexpr (traits::is_bigint_v<Tp>) {
                return Tp(std::to_string(static_cast<unsigned long long>(a)));
            } else if constexpr (traits::is_int128_v<Tp>) {
                return Tp(static_cast<__int128>(a));
            } else if constexpr (traits::is_uint128_v<Tp>) {
                return Tp(static_cast<unsigned __int128>(a));
            } else {
                return static_cast<Tp>(a);
            }
        };

        auto [p, q] = alg::math::approx_fraction(
            v, mden, has_bound, bound,
            [](const Tp& t) { return alg::math::to_long_double(t); },
            from_ld
        );
        return fraction(is_neg ? alg::math::negate(p) : p, q);
    }

    constexpr const Tp& num() const noexcept {
        return x;
    }

    constexpr const Tp& den() const noexcept {
        return y;
    }

    constexpr explicit operator bool() const noexcept {
        return !is_nan_f(*this) && x != Tp(0);
    }

    constexpr explicit operator Tp() const {
        return y == Tp(0) ? Tp(0) : x / y;
    }

    explicit operator double() const {
        return static_cast<double>(static_cast<long double>(*this));
    }

    explicit operator long double() const {
        if (is_nan_f(*this)) {
            return std::numeric_limits<long double>::quiet_NaN();
        }
        if (is_inf_f(*this)) {
            return alg::math::is_negative(x)
                ? -std::numeric_limits<long double>::infinity()
                : std::numeric_limits<long double>::infinity();
        }
        if (x == Tp(0)) {
            return 0.0L;
        }
        return alg::math::to_long_double(x) / alg::math::to_long_double(y);
    }

    constexpr fraction inv() const {
        if (is_nan_f(*this)) {
            return nan();
        }
        if (y == Tp(0)) {
            return fraction();
        }
        if (x == Tp(0)) {
            return inf(false);
        }
        if (alg::math::is_negative(x)) {
            return raw(alg::math::negate(y), alg::math::negate(x));
        }
        return raw(y, x);
    }

    constexpr fraction abs() const {
        if (is_nan_f(*this)) {
            return nan();
        }
        if (alg::math::is_negative(x)) {
            return raw(alg::math::negate(x), y);
        }
        return *this;
    }

    fraction limit_denominator(const Tp& max_den = default_max_den()) const {
        if (!is_finite_f(*this)) {
            return *this;
        }
        Tp mden = (max_den < Tp(1)) ? Tp(1) : max_den;
        if (y <= mden) {
            return *this;
        }

        bool is_neg = alg::math::is_negative(x);
        Tp ax = is_neg ? alg::math::negate(x) : x;
        auto [p, q] = alg::math::limit_denominator(ax, y, mden);
        return fraction(is_neg ? alg::math::negate(p) : p, q);
    }

    template <typename Int>
    requires (traits::is_integral<Int>::value && !std::same_as<std::remove_cvref_t<Int>, bool>)
    constexpr fraction pow(Int exp) const {
        if (is_nan_f(*this)) {
            return nan();
        }
        if (exp == 0) {
            return fraction(Tp(1));
        }

        bool neg_exp = false;
        using uint_t = traits::make_unsigned_t<Int>;
        uint_t e = static_cast<uint_t>(exp);
        if constexpr (traits::is_signed_int<Int>::value) {
            if (exp < 0) {
                neg_exp = true;
                e = static_cast<uint_t>(0) - e;
            }
        }

        if (is_inf_f(*this)) {
            return neg_exp ? fraction() : inf(alg::math::is_negative(x) && (e & 1U));
        }
        if (x == Tp(0)) {
            return neg_exp ? inf(false) : fraction();
        }

        fraction base = neg_exp ? inv() : *this;
        fraction res(Tp(1));
        while (e > 0) {
            if (e & 1U) {
                res *= base;
            }
            e >>= 1;
            if (e > 0) {
                base *= base;
            }
        }
        return res;
    }

    std::string to_decimal(int precision = 6, bool show_pos = false) const {
        if (is_nan_f(*this)) {
            return "nan";
        }
        if (is_inf_f(*this)) {
            return alg::math::is_negative(x) ? "-inf" : (show_pos ? "+inf" : "inf");
        }
        return alg::math::div_to_decimal(x, y, precision, show_pos);
    }

    constexpr fraction operator+() const noexcept {
        return *this;
    }

    constexpr fraction operator-() const {
        if (is_nan_f(*this) || x == Tp(0)) {
            return *this;
        }
        return raw(alg::math::negate(x), y);
    }

    constexpr fraction& operator+=(const fraction& rhs) {
        return add_sub<true>(rhs);
    }

    constexpr fraction& operator-=(const fraction& rhs) {
        return add_sub<false>(rhs);
    }

    constexpr fraction& operator*=(const fraction& rhs) {
        if (y == Tp(0) || rhs.y == Tp(0)) {
            if (is_nan_f(*this) || is_nan_f(rhs) || x == Tp(0) || rhs.x == Tp(0)) {
                return *this = nan();
            }
            return *this = inf(sign_f(*this) * sign_f(rhs) < 0);
        }
        if (x == Tp(0) || rhs.x == Tp(0)) {
            x = 0;
            y = 1;
            return *this;
        }
        Tp g1 = alg::math::gcd(x, rhs.y);
        Tp g2 = alg::math::gcd(rhs.x, y);
        x = (x / g1) * (rhs.x / g2);
        y = (y / g2) * (rhs.y / g1);
        return *this;
    }

    constexpr fraction& operator/=(const fraction& rhs) {
        if (y == Tp(0) || rhs.y == Tp(0)) {
            if (is_nan_f(*this) || is_nan_f(rhs) || (y == Tp(0) && rhs.y == Tp(0))) {
                return *this = nan();
            }
            if (y == Tp(0)) {
                bool neg = (rhs.x == Tp(0))
                    ? (sign_f(*this) < 0)
                    : (sign_f(*this) * sign_f(rhs) < 0);
                return *this = inf(neg);
            }
            x = 0;
            y = 1;
            return *this;
        }
        if (rhs.x == Tp(0)) {
            return *this = (x == Tp(0)) ? nan() : inf(sign_f(*this) < 0);
        }
        if (x == Tp(0)) {
            return *this;
        }

        Tp rn = rhs.y;
        Tp rd = rhs.x;
        if (alg::math::is_negative(rd)) {
            rn = alg::math::negate(rn);
            rd = alg::math::negate(rd);
        }
        Tp g1 = alg::math::gcd(x, rd);
        Tp g2 = alg::math::gcd(rn, y);
        x = (x / g1) * (rn / g2);
        y = (y / g2) * (rd / g1);
        return *this;
    }

    constexpr fraction& operator++() {
        return *this += Tp(1);
    }

    constexpr fraction operator++(int) {
        fraction tmp = *this;
        ++(*this);
        return tmp;
    }

    constexpr fraction& operator--() {
        return *this -= Tp(1);
    }

    constexpr fraction operator--(int) {
        fraction tmp = *this;
        --(*this);
        return tmp;
    }

    friend constexpr fraction operator+(fraction lhs, const fraction& rhs) {
        return lhs += rhs;
    }

    friend constexpr fraction operator-(fraction lhs, const fraction& rhs) {
        return lhs -= rhs;
    }

    friend constexpr fraction operator*(fraction lhs, const fraction& rhs) {
        return lhs *= rhs;
    }

    friend constexpr fraction operator/(fraction lhs, const fraction& rhs) {
        return lhs /= rhs;
    }

    friend constexpr bool operator==(const fraction& lhs, const fraction& rhs) noexcept {
        return !is_nan_f(lhs) && !is_nan_f(rhs) && lhs.x == rhs.x && lhs.y == rhs.y;
    }

    friend constexpr std::partial_ordering operator<=>(const fraction& lhs, const fraction& rhs) {
        if (is_nan_f(lhs) || is_nan_f(rhs)) {
            return std::partial_ordering::unordered;
        }

        bool li = (lhs.y == Tp(0));
        bool ri = (rhs.y == Tp(0));
        if (li || ri) {
            int ls = li ? (alg::math::is_negative(lhs.x) ? -1 : 1) : 0;
            int rs = ri ? (alg::math::is_negative(rhs.x) ? -1 : 1) : 0;
            if (ls == rs) {
                return std::partial_ordering::equivalent;
            }
            return ls < rs ? std::partial_ordering::less : std::partial_ordering::greater;
        }
        if (lhs.x == rhs.x && lhs.y == rhs.y) {
            return std::partial_ordering::equivalent;
        }

        int ls = sign_f(lhs);
        int rs = sign_f(rhs);
        if (ls != rs) {
            return ls < rs ? std::partial_ordering::less : std::partial_ordering::greater;
        }
        if (lhs.y == rhs.y) {
            return lhs.x < rhs.x ? std::partial_ordering::less : std::partial_ordering::greater;
        }

        if constexpr (traits::has_wider_type_v<Tp>) {
            using wide_t = traits::make_wider_t<Tp>;
            wide_t a = static_cast<wide_t>(lhs.x) * static_cast<wide_t>(rhs.y);
            wide_t b = static_cast<wide_t>(rhs.x) * static_cast<wide_t>(lhs.y);
            if (a < b) {
                return std::partial_ordering::less;
            }
            if (a > b) {
                return std::partial_ordering::greater;
            }
            return std::partial_ordering::equivalent;
        } else {
            auto ord = alg::math::cmp_fraction_cf(
                alg::math::uabs(lhs.x), alg::math::uabs(lhs.y),
                alg::math::uabs(rhs.x), alg::math::uabs(rhs.y)
            );
            if (ls < 0) {
                if (ord == std::partial_ordering::less) {
                    return std::partial_ordering::greater;
                }
                if (ord == std::partial_ordering::greater) {
                    return std::partial_ordering::less;
                }
            }
            return ord;
        }
    }

    friend std::istream& operator>>(std::istream& is, fraction& f) {
        long double value = 0;
        if (is >> value) {
            f = from_float(value);
        }
        return is;
    }

    friend std::ostream& operator<<(std::ostream& os, const fraction& f) {
        bool show_pos = (os.flags() & std::ios_base::showpos) != 0;
        return os << f.to_decimal(static_cast<int>(os.precision()), show_pos);
    }

private:
    static constexpr bool is_nan_f(const fraction& f) noexcept {
        return f.y == Tp(0) && f.x == Tp(0);
    }

    static constexpr bool is_inf_f(const fraction& f) noexcept {
        return f.y == Tp(0) && f.x != Tp(0);
    }

    static constexpr bool is_finite_f(const fraction& f) noexcept {
        return f.y != Tp(0);
    }

    static constexpr int sign_f(const fraction& f) noexcept {
        if (f.x == Tp(0)) return 0;
        if constexpr (traits::is_signed_int<Tp>::value || traits::is_int128_v<Tp> || traits::is_bigint_v<Tp>) {
            return f.x < Tp(0) ? -1 : 1;
        } else {
            return 1;
        }
    }

    Tp x;
    Tp y;

    static constexpr fraction raw(Tp n, Tp d) noexcept {
        fraction f;
        f.x = std::move(n);
        f.y = std::move(d);
        return f;
    }

    constexpr void normalize() {
        if (y == Tp(0)) {
            if (x != Tp(0)) {
                x = alg::math::is_negative(x) ? Tp(-1) : Tp(1);
            }
            return;
        }
        if (x == Tp(0)) {
            y = 1;
            return;
        }
        if (alg::math::is_negative(y)) {
            x = alg::math::negate(x);
            y = alg::math::negate(y);
        }
        if (y != Tp(1)) {
            Tp g = alg::math::gcd(x, y);
            if (g != Tp(1)) {
                x /= g;
                y /= g;
            }
        }
    }

    template <bool Add>
    constexpr fraction& add_sub(const fraction& rhs) {
        if (y == Tp(0) || rhs.y == Tp(0)) {
            if (is_nan_f(*this) || is_nan_f(rhs)) {
                return *this = nan();
            }
            if (y == Tp(0) && rhs.y == Tp(0)) {
                bool same = Add ? (sign_f(*this) == sign_f(rhs))
                                : (sign_f(*this) != sign_f(rhs));
                return same ? *this : (*this = nan());
            }
            return (y == Tp(0)) ? *this : (*this = (Add ? rhs : -rhs));
        }
        if (rhs.x == Tp(0)) {
            return *this;
        }
        if (x == Tp(0)) {
            return *this = (Add ? rhs : -rhs);
        }

        using wide_t = traits::make_wider_t<Tp>;
        if (y == rhs.y) {
            wide_t num = Add ? (static_cast<wide_t>(x) + static_cast<wide_t>(rhs.x))
                             : (static_cast<wide_t>(x) - static_cast<wide_t>(rhs.x));
            if (num == wide_t(0)) {
                x = 0;
                y = 1;
                return *this;
            }
            wide_t g = alg::math::gcd(num, static_cast<wide_t>(y));
            x = static_cast<Tp>(num / g);
            y = static_cast<Tp>(static_cast<wide_t>(y) / g);
            return *this;
        }
        if (rhs.y == Tp(1)) {
            wide_t t = static_cast<wide_t>(rhs.x) * static_cast<wide_t>(y);
            x = static_cast<Tp>(Add ? (static_cast<wide_t>(x) + t) : (static_cast<wide_t>(x) - t));
            return *this;
        }
        if (y == Tp(1)) {
            wide_t t = static_cast<wide_t>(x) * static_cast<wide_t>(rhs.y);
            x = static_cast<Tp>(Add ? (t + static_cast<wide_t>(rhs.x)) : (t - static_cast<wide_t>(rhs.x)));
            y = rhs.y;
            return *this;
        }

        Tp g = alg::math::gcd(y, rhs.y);
        wide_t a = static_cast<wide_t>(y / g);
        wide_t b = static_cast<wide_t>(rhs.y / g);
        wide_t num = Add ? (static_cast<wide_t>(x) * b + static_cast<wide_t>(rhs.x) * a)
                         : (static_cast<wide_t>(x) * b - static_cast<wide_t>(rhs.x) * a);
        if (num == wide_t(0)) {
            x = 0;
            y = 1;
            return *this;
        }
        wide_t g2 = alg::math::gcd(num, static_cast<wide_t>(g));
        x = static_cast<Tp>(num / g2);
        y = static_cast<Tp>(a * (static_cast<wide_t>(rhs.y) / g2));
        return *this;
    }
};

} // namespace ds

namespace traits {

template <typename Tp>
inline constexpr bool is_fraction_v<ds::fraction<Tp>> = true;

} // namespace traits

} // namespace cp
#endif
