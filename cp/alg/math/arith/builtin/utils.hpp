#include <limits>
#include <string>

#include "../../../../traits/make_unsigned.hpp"
#include "../../../../traits/type_traits.hpp"

#ifndef CP_ALG_MATH_ARITH_BUILTIN_UTILS
#define CP_ALG_MATH_ARITH_BUILTIN_UTILS
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Kiểm tra `x` có nhỏ hơn 0 hay không (an toàn với kiểu không dấu và `__int128`).
 */
template <typename Tp>
requires (std::is_arithmetic_v<std::remove_cvref_t<Tp>> || traits::is_integral<std::remove_cvref_t<Tp>>::value)
constexpr bool is_negative(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::is_unsigned_int<base_t>::value) {
        return false;
    } else {
        return x < base_t(0);
    }
}

/**
 * @brief Đảo dấu an toàn (tránh UB với `INT64_MIN`, hỗ trợ `__int128`).
 */
template <typename Tp>
requires (std::is_arithmetic_v<std::remove_cvref_t<Tp>> || traits::is_integral<std::remove_cvref_t<Tp>>::value)
constexpr Tp negate(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::is_integral<base_t>::value && traits::is_signed_int<base_t>::value) {
        using uint_t = traits::make_unsigned_t<base_t>;
        return static_cast<base_t>(static_cast<uint_t>(0) - static_cast<uint_t>(x));
    } else {
        return -x;
    }
}

/**
 * @brief Chuyển kiểu số cơ bản (gồm `__int128`) sang `long double`.
 */
template <typename Tp>
requires (std::is_arithmetic_v<std::remove_cvref_t<Tp>> || traits::is_integral<std::remove_cvref_t<Tp>>::value)
constexpr long double to_long_double(const Tp& x) noexcept {
    return static_cast<long double>(x);
}

/**
 * @brief Chuyển kiểu số cơ bản sang `std::string`.
 */
template <typename Tp>
requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>
inline std::string to_string(const Tp& x) {
    return std::to_string(x);
}

/**
 * @brief Trả về giá trị dương lớn nhất của kiểu số cơ bản (gồm `__int128` / `unsigned __int128`).
 */
template <typename Tp>
requires (std::is_arithmetic_v<std::remove_cvref_t<Tp>> || traits::is_integral<std::remove_cvref_t<Tp>>::value)
constexpr Tp max_positive() noexcept {
    using base_t = std::remove_cvref_t<Tp>;
#ifdef __SIZEOF_INT128__
    if constexpr (std::is_same_v<base_t, __int128>) {
        return static_cast<__int128>((~static_cast<unsigned __int128>(0)) >> 1);
    } else if constexpr (std::is_same_v<base_t, unsigned __int128>) {
        return ~static_cast<unsigned __int128>(0);
    }
#endif
    return std::numeric_limits<base_t>::max();
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
