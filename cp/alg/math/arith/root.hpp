#include <cmath>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "../mod/sqrt_mod.hpp"
#include "../../../traits/is_bigint.hpp"
#include "../../../traits/is_float128.hpp"
#include "../../../traits/is_fraction.hpp"
#include "../../../traits/is_int128.hpp"
#include "../../../traits/is_modint.hpp"
#include "../../../traits/is_real.hpp"
#include "../../../traits/type_traits.hpp"

#ifndef CP_ALG_MATH_ARITH_ROOT
#define CP_ALG_MATH_ARITH_ROOT
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
constexpr Tp isqrt(const Tp& n);

/**
 * @brief Căn bậc hai cho số thực, `real`, `float128`, `fraction`, `modint`, `bigint`.
 */
template <typename Tp>
constexpr auto sqrt(const Tp& x) {
    if constexpr (traits::modint<Tp>) {
        auto r = sqrt_mod(x.val(), x.mod());
        return r ? std::optional<Tp>(Tp(*r)) : std::nullopt;
    } else if constexpr (traits::fraction<Tp>) {
        using val_t = typename Tp::value_type;
        if (x.den() == val_t(0) && x.num() == val_t(0)) {
            return Tp::nan();
        }
        if constexpr (traits::is_signed_int<val_t>::value || traits::is_int128_v<val_t> || traits::is_bigint_v<val_t>) {
            if (x.num() < val_t(0)) {
                return Tp::nan();
            }
        }
        if (x.num() == val_t(0) || x.den() == val_t(0)) {
            return x;
        }
        auto sn = isqrt(x.num());
        auto sd = isqrt(x.den());
        if (sn * sn == x.num() && sd * sd == x.den()) {
            return Tp(sn, sd);
        }
        return Tp::from_float(std::sqrt(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::sqrt(x.val()));
    } else if constexpr (traits::float128<Tp>) {
        using raw_t = std::decay_t<decltype(x.val())>;
        if (x.val() < 0.0) {
            return Tp(-1.0);
        }
        if (x.val() == 0.0) {
            return Tp(0.0);
        }

        raw_t val = x.val();
        raw_t guess = static_cast<double>(val) > 0 ? __builtin_sqrt(static_cast<double>(val)) : 1.0;
        for (int i = 0; i < 10; ++i) {
            guess = 0.5 * (guess + val / guess);
        }
        return Tp(guess);
    } else if constexpr (traits::bigint<Tp>) {
        if (x.is_zero()) {
            return Tp(0);
        }
        if (x.sign() < 0) {
            throw std::runtime_error("Square root of negative number");
        }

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

/**
 * @brief Căn bậc hai nguyên `floor(sqrt(n))`.
 */
template <typename Tp>
constexpr Tp isqrt(const Tp& n) {
    if (n <= Tp(1)) {
        return n < Tp(0) ? Tp(0) : n;
    }
    if constexpr (traits::bigint<Tp>) {
        return sqrt(n);
    } else if constexpr (traits::int128<Tp> || traits::uint128<Tp>) {
        auto v = n.val();
        auto r = static_cast<decltype(v)>(std::sqrt(static_cast<long double>(v)));
        if (r <= 0) {
            r = 1;
        }
        while (r > v / r) {
            --r;
        }
        while (r < v / (r + 1)) {
            ++r;
        }
        return Tp(r);
    } else {
        Tp r = static_cast<Tp>(std::sqrt(static_cast<long double>(n)));
        if (r <= 0) {
            r = 1;
        }
        while (r > n / r) {
            --r;
        }
        while (r < n / (r + 1)) {
            ++r;
        }
        return r;
    }
}

/**
 * @brief Căn bậc ba.
 */
template <typename Tp>
constexpr auto cbrt(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::cbrt(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::cbrt(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::cbrt(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::cbrt: unsupported type");
    }
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
