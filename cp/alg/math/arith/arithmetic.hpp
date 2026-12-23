#include <algorithm>
#include <cmath>
#include <concepts>
#include <type_traits>

#include "../../../traits/is_real.hpp"
#include "../../../traits/is_modint.hpp"
#include "../../../traits/is_int128.hpp"
#include "../../../traits/is_float128.hpp"
#include "../../../traits/is_bigint.hpp"
#include "../../../traits/is_fraction.hpp"
#include "../../../traits/make_unsigned.hpp"
#include "../../../traits/type_traits.hpp"

#ifndef CP_ALG_MATH_ARITH_ARITHMETIC
#define CP_ALG_MATH_ARITH_ARITHMETIC
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Trả về giá trị tuyệt đối của `x`.
 */
template <typename Tp>
constexpr auto abs(const Tp& x) {
    if constexpr (std::is_unsigned_v<Tp> || traits::modint<Tp> || traits::uint128<Tp>) {
        return x;
    } else if constexpr (traits::fraction<Tp>) {
        return x.abs();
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

/**
 * @brief Giá trị tuyệt đối dạng không dấu (an toàn với INT64_MIN / INT128_MIN).
 */
template <typename Tp>
constexpr auto uabs(const Tp& x) noexcept {
    if constexpr (traits::is_integral<Tp>::value) {
        using uint_t = traits::make_unsigned_t<Tp>;
        uint_t u = static_cast<uint_t>(x);
        if constexpr (traits::is_signed_int<Tp>::value) {
            if (x < 0) {
                u = static_cast<uint_t>(0) - u;
            }
        }
        return u;
    } else if constexpr (traits::uint128<Tp>) {
        return x;
    } else {
        return abs(x);
    }
}

/**
 * @brief Hàm dấu (signum): trả về 1 nếu dương, -1 nếu âm, 0 nếu bằng 0 (hoặc NaN).
 */
template <typename Tp>
constexpr int sign(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        using val_t = typename Tp::value_type;
        if (x.num() == val_t(0)) {
            return 0;
        }
        if constexpr (traits::is_signed_int<val_t>::value || traits::is_int128_v<val_t> || traits::is_bigint_v<val_t>) {
            return x.num() < val_t(0) ? -1 : 1;
        } else {
            return 1;
        }
    } else if constexpr (traits::bigint<Tp>) {
        return x.sign();
    } else {
        if (x > Tp(0)) {
            return 1;
        }
        if (x < Tp(0)) {
            return -1;
        }
        return 0;
    }
}

/**
 * @brief Nghịch đảo nhân `1 / x`.
 */
template <typename Tp>
constexpr Tp inv(const Tp& x) {
    if constexpr (requires(Tp v) { v.inv(); }) {
        return x.inv();
    } else {
        return Tp(1) / x;
    }
}

/**
 * @brief Lũy thừa `base^exp`.
 */
template <typename T1, typename T2>
constexpr auto pow(T1 base, T2 exp) {
    if constexpr (traits::fraction<T1> && traits::fraction<T2>) {
        using val1_t = typename T1::value_type;
        using val2_t = typename T2::value_type;
        if ((base.den() == val1_t(0) && base.num() == val1_t(0)) ||
            (exp.den() == val2_t(0) && exp.num() == val2_t(0))) {
            return T1::nan();
        }
        if (exp.den() != val2_t(0) && exp.num() == val2_t(0)) {
            return T1(1);
        }
        return T1::from_float(std::pow(static_cast<long double>(base), static_cast<long double>(exp)));
    } else if constexpr (requires { base.pow(exp); }) {
        return base.pow(exp);
    } else if constexpr (std::is_integral_v<T2>) {
        T1 res = T1(1);
        while (exp > 0) {
            if (exp & 1) {
                res *= base;
            }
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

/**
 * @brief Làm tròn xuống số nguyên gần nhất.
 */
template <typename Tp>
constexpr auto floor(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        using val_t = typename Tp::value_type;
        if (x.den() == val_t(0)) {
            return x;
        }
        val_t q = x.num() / x.den();
        val_t r = x.num() - q * x.den();
        if (r < val_t(0)) {
            q -= val_t(1);
        }
        return Tp(q);
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::floor(x.val()));
    } else if constexpr (traits::float128<Tp>) {
        long long int_part = static_cast<long long>(x.val());
        if (x.val() < int_part) {
            return Tp(int_part - 1);
        }
        return Tp(int_part);
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::floor(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::floor: unsupported type");
    }
}

/**
 * @brief Làm tròn lên số nguyên gần nhất.
 */
template <typename Tp>
constexpr auto ceil(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        using val_t = typename Tp::value_type;
        if (x.den() == val_t(0)) {
            return x;
        }
        val_t q = x.num() / x.den();
        val_t r = x.num() - q * x.den();
        if (r > val_t(0)) {
            q += val_t(1);
        }
        return Tp(q);
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::ceil(x.val()));
    } else if constexpr (traits::float128<Tp>) {
        long long int_part = static_cast<long long>(x.val());
        if (x.val() > int_part) {
            return Tp(int_part + 1);
        }
        return Tp(int_part);
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::ceil(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::ceil: unsupported type");
    }
}

/**
 * @brief Làm tròn đến số nguyên gần nhất (0.5 làm tròn ra xa 0).
 */
template <typename Tp>
constexpr auto round(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        using val_t = typename Tp::value_type;
        if (x.den() == val_t(0)) {
            return x;
        }
        bool neg = x.num() < val_t(0);
        val_t q = x.num() / x.den();
        val_t r = x.num() - q * x.den();
        if (neg) {
            q = -q;
            r = -r;
        }
        if (r >= x.den() - r) {
            q += val_t(1);
        }
        return Tp(neg ? -q : q);
    } else if constexpr (traits::real<Tp>) {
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
