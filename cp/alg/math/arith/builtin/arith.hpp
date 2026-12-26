#include <cmath>

#include "../../../../traits/make_unsigned.hpp"
#include "../../../../traits/type_traits.hpp"

#ifndef CP_ALG_MATH_ARITH_BUILTIN_ARITH
#define CP_ALG_MATH_ARITH_BUILTIN_ARITH
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Trả về giá trị tuyệt đối của kiểu số cơ bản `x`.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto abs(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (std::is_unsigned_v<base_t>) {
        return x;
    } else {
        return std::abs(x);
    }
}

/**
 * @brief Giá trị tuyệt đối dạng không dấu (an toàn với INT64_MIN).
 */
template <typename Tp>
requires traits::is_integral<std::remove_cvref_t<Tp>>::value
constexpr auto uabs(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    using uint_t = traits::make_unsigned_t<base_t>;
    uint_t u = static_cast<uint_t>(x);
    if constexpr (traits::is_signed_int<base_t>::value) {
        if (x < base_t(0)) {
            u = uint_t(0) - u;
        }
    }
    return u;
}

/**
 * @brief Hàm dấu (signum): trả về 1 nếu dương, -1 nếu âm, 0 nếu bằng 0 (hoặc NaN).
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr int sign(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if (x > base_t(0)) {
        return 1;
    }
    if (x < base_t(0)) {
        return -1;
    }
    return 0;
}

/**
 * @brief Nghịch đảo nhân `1 / x` cho kiểu số cơ bản.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr Tp inv(const Tp& x) {
    return Tp(1) / x;
}

/**
 * @brief Lũy thừa `base^exp` với số mũ nguyên (binary exponentiation).
 */
template <typename T1, typename T2>
requires (std::is_arithmetic_v<std::remove_cvref_t<T1>> && std::is_integral_v<std::remove_cvref_t<T2>>)
constexpr T1 pow(T1 base, T2 exp) {
    T1 res = T1(1);
    while (exp > 0) {
        if (exp & 1) {
            res *= base;
        }
        base *= base;
        exp >>= 1;
    }
    return res;
}

/**
 * @brief Lũy thừa `base^exp` cho kiểu số cơ bản với số mũ thực.
 */
template <typename T1, typename T2>
requires (std::is_arithmetic_v<std::remove_cvref_t<T1>> && std::is_floating_point_v<std::remove_cvref_t<T2>>)
constexpr auto pow(T1 base, T2 exp) {
    return std::pow(base, exp);
}

/**
 * @brief Làm tròn xuống số nguyên gần nhất.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto floor(const Tp& x) {
    return std::floor(x);
}

/**
 * @brief Làm tròn lên số nguyên gần nhất.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto ceil(const Tp& x) {
    return std::ceil(x);
}

/**
 * @brief Làm tròn đến số nguyên gần nhất (0.5 làm tròn ra xa 0).
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto round(const Tp& x) {
    return std::round(x);
}

/**
 * @brief Làm tròn đến chữ số thập phân thứ `k` (k < 0 làm tròn hàng chục, trăm, ...).
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
constexpr auto round(const Tp& x, int k) {
    using base_t = std::remove_cvref_t<Tp>;

    if constexpr (traits::is_integral<base_t>::value) {
        if (k >= 0 || sign(x) == 0) {
            return x;
        }

        auto ux = uabs(x);
        using uint_t = decltype(ux);

        for (int i = 0; i < -k - 1; ++i) {
            ux /= uint_t(10);
            if (ux == uint_t(0)) {
                return base_t(0);
            }
        }

        uint_t rem = ux % uint_t(10);

        ux /= uint_t(10);
        if (rem >= uint_t(5)) {
            ux += uint_t(1);
        }

        if (ux == uint_t(0)) {
            return base_t(0);
        }

        for (int i = 0; i < -k; ++i) {
            ux *= uint_t(10);
        }

        return sign(x) < 0 ? static_cast<base_t>(uint_t(0) - ux) : static_cast<base_t>(ux);
    } else {
        if (k == 0) {
            return round(x);
        }

        if (!std::isfinite(x) || x == base_t(0)) {
            return x;
        }

        auto scale = pow(base_t(10), abs(k));
        if (k > 0 && (std::isinf(scale) || !std::isfinite(x * scale))) {
            return x;
        }
        if (k < 0 && std::isinf(scale)) {
            return std::copysign(base_t(0), x);
        }
        return k > 0 ? round(x * scale) / scale : round(x / scale) * scale;
    }
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
