#include <cmath>
#include <concepts>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "../mod/sqrt_mod.hpp"
#include "../../../traits/is_bigint.hpp"
#include "../../../traits/is_float128.hpp"
#include "../../../traits/is_int128.hpp"
#include "../../../traits/is_modint.hpp"
#include "../../../traits/is_real.hpp"

#ifndef CP_ALG_MATH_ARITH_ARITHMETIC
#define CP_ALG_MATH_ARITH_ARITHMETIC
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
constexpr auto abs(const Tp& x) {
    if constexpr (std::is_unsigned_v<Tp> || traits::modint<Tp> || traits::uint128<Tp>) {
        return x;
    } else if constexpr (traits::real<Tp> || traits::float128<Tp> || traits::int128<Tp>) {
        return (x < Tp(0)) ? -x : x;
    } else if constexpr (traits::bigint<Tp>) {
        return (x.sign() < 0) ? -x : x;
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::abs(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::abs: unsupported type");
    }
}

template <typename T1, typename T2>
constexpr auto pow(T1 base, T2 exp) {
    if constexpr (requires { base.pow(exp); }) {
        return base.pow(exp);
    } else if constexpr (std::is_integral_v<T2>) {
        T1 res = T1(1);
        while (exp > 0) {
            if (exp & 1)
                res *= base;
            base *= base;
            exp >>= 1;
        }
        return res;
    } else if constexpr (traits::real<T1> && traits::real<T2>) {
        return T1(std::pow(base.val(), exp.val()));
    } else if constexpr (traits::real<T1> && std::is_arithmetic_v<T2>) {
        return T1(std::pow(base.val(), exp));
    } else {
        return std::pow(base, exp);
    }
}

template <typename Tp>
constexpr Tp inv(const Tp& x) {
    if constexpr (requires(Tp v) { v.inv(); }) {
        return x.inv();
    } else {
        return Tp(1) / x;
    }
}

template <typename Tp>
constexpr auto sqrt(const Tp& x) {
    if constexpr (traits::modint<Tp>) {
        auto r = sqrt_mod(x.val(), x.mod());
        return r ? std::optional<Tp>(Tp(*r)) : std::nullopt;
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::sqrt(x.val()));
    } else if constexpr (traits::float128<Tp>) {
        using raw_t = std::decay_t<decltype(x.val())>;
        if (x.val() < 0.0) 
            return Tp(-1.0);
        if (x.val() == 0.0) 
            return Tp(0.0);

        raw_t val = x.val();
        raw_t guess = static_cast<double>(val) > 0 ? __builtin_sqrt(static_cast<double>(val)) : 1.0;
        for (int i = 0; i < 10; ++i) {
            guess = 0.5 * (guess + val / guess);
        }
        return Tp(guess);
    } else if constexpr (traits::bigint<Tp>) {
        if (x.is_zero()) 
            return Tp(0);
        if (x.sign() < 0) 
            throw std::runtime_error("Square root of negative number");

        const auto& d = x.val();
        int n = static_cast<int>(d.size());
        if (n == 1) {
            return Tp(static_cast<long long>(std::sqrt(static_cast<double>(d[0]))));
        }

        int k = n / 2;
        std::vector<int> g;
        if (n % 2 == 1) {
            long long top = static_cast<long long>(std::sqrt(static_cast<double>(d.back()))) + 1;
            if (top >= Tp::base) {
                g.assign(k + 2, 0);
                g.back() = 1;
            } else {
                g.assign(k + 1, 0);
                g.back() = static_cast<int>(top);
            }
        } else {
            double top_val = (static_cast<double>(d.back()) + 1.0) * Tp::base;
            long long top = static_cast<long long>(std::sqrt(top_val)) + 1;
            if (top >= Tp::base) {
                g.assign(k + 1, 0);
                g.back() = 1;
            } else {
                g.assign(k, 0);
                g.back() = static_cast<int>(top);
            }
        }

        Tp cur = Tp::raw(1, std::move(g));
        Tp nxt = (cur + x / cur) / 2;
        while (nxt < cur) {
            cur = std::move(nxt);
            nxt = (cur + x / cur) / 2;
        }
        return cur;
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::sqrt(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::sqrt: unsupported type");
    }
}

template <typename Tp>
constexpr auto cbrt(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::cbrt(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::cbrt(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::cbrt: unsupported type");
    }
}

template <typename Tp>
constexpr auto log(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::log(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::log(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::log: unsupported type");
    }
}

template <typename Tp>
constexpr auto log10(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::log10(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::log10(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::log10: unsupported type");
    }
}

template <typename T1, typename T2>
constexpr auto log(const T1& a, const T2& b) {
    return log(b) / log(a);
}

template <typename T1, typename T2>
constexpr int log_floor(T1 a_in, T2 b_in) requires (std::integral<T1> && std::integral<T2>) {
    using com_t = std::common_type_t<T1, T2>;
    com_t a = static_cast<com_t>(a_in);
    com_t b = static_cast<com_t>(b_in);

    if (a <= 1 || b <= 0)
        return 0;

    int res = 0;
    while (b >= a) {
        b /= a;
        res++;
    }
    return res;
}

template <typename T1, typename T2>
constexpr int log_ceil(T1 a_in, T2 b_in) requires (std::integral<T1> && std::integral<T2>) {
    using com_t = std::common_type_t<T1, T2>;
    com_t a = static_cast<com_t>(a_in);
    com_t b = static_cast<com_t>(b_in);

    if (a <= 1 || b <= 0)
        return 0;

    int res = 0;
    bool is_perfect_power = true;

    while (b >= a) {
        if (b % a != 0)
            is_perfect_power = false;
        b /= a;
        res++;
    }

    if (b > 1)
        is_perfect_power = false;

    return is_perfect_power ? res : res + 1;
}

template <typename Tp>
constexpr auto exp(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::exp(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::exp(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::exp: unsupported type");
    }
}

template <typename Tp>
constexpr auto sin(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::sin(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::sin(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::sin: unsupported type");
    }
}

template <typename Tp>
constexpr auto cos(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::cos(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::cos(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::cos: unsupported type");
    }
}

template <typename Tp>
constexpr auto tan(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::tan(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::tan(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::tan: unsupported type");
    }
}

template <typename Tp>
constexpr auto asin(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::asin(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::asin(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::asin: unsupported type");
    }
}

template <typename Tp>
constexpr auto acos(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::acos(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::acos(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::acos: unsupported type");
    }
}

template <typename Tp>
constexpr auto atan(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::atan(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::atan(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::atan: unsupported type");
    }
}

template <typename Tp>
constexpr auto atan2(const Tp& y, const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::atan2(y.val(), x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::atan2(y, x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::atan2: unsupported types");
    }
}

template <typename Tp>
constexpr auto floor(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::floor(x.val()));
    } else if constexpr (traits::float128<Tp>) {
        long long int_part = static_cast<long long>(x.val());
        if (x.val() < int_part) 
            return Tp(int_part - 1);
        return Tp(int_part);
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::floor(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::floor: unsupported type");
    }
}

template <typename Tp>
constexpr auto ceil(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::ceil(x.val()));
    } else if constexpr (traits::float128<Tp>) {
        long long int_part = static_cast<long long>(x.val());
        if (x.val() > int_part) 
            return Tp(int_part + 1);
        return Tp(int_part);
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::ceil(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::ceil: unsupported type");
    }
}

template <typename Tp>
constexpr auto round(const Tp& x) {
    if constexpr (traits::real<Tp>) {
        return Tp(std::round(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::round(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::round: unsupported type");
    }
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
