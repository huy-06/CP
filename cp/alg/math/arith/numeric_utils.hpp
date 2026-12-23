#include <concepts>
#include <limits>
#include <string>
#include <type_traits>

#include "int128_io.hpp"
#include "../../../traits/is_bigint.hpp"
#include "../../../traits/is_int128.hpp"
#include "../../../traits/make_unsigned.hpp"
#include "../../../traits/type_traits.hpp"

#ifndef CP_ALG_MATH_ARITH_NUMERIC_UTILS
#define CP_ALG_MATH_ARITH_NUMERIC_UTILS
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Kiểm tra `x` có nhỏ hơn 0 hay không (an toàn với kiểu không dấu).
 */
template <typename Tp>
constexpr bool is_negative(const Tp& x) noexcept {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::is_unsigned_int<base_t>::value || traits::uint128<base_t>) {
        return false;
    } else {
        return x < base_t(0);
    }
}

/**
 * @brief Đảo dấu an toàn (tránh UB với INT64_MIN / INT128_MIN).
 */
template <typename Tp>
constexpr Tp negate(const Tp& x) {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::is_integral<base_t>::value && traits::is_signed_int<base_t>::value) {
        using uint_t = traits::make_unsigned_t<base_t>;
        return static_cast<base_t>(static_cast<uint_t>(0) - static_cast<uint_t>(x));
    } else {
        return -x;
    }
}

/**
 * @brief Chuyển giá trị số (`int`, `long long`, `__int128`, `int128`, `bigint`, float) sang `long double`.
 */
template <typename Tp>
inline long double to_long_double(const Tp& x) {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::is_int128_v<base_t> || traits::is_uint128_v<base_t>) {
        return static_cast<long double>(x.val());
    } else if constexpr (traits::is_bigint_v<base_t>) {
        return std::stold(x.to_string());
    } else if constexpr (requires { x.val(); }) {
        return static_cast<long double>(x.val());
    } else {
        return static_cast<long double>(x);
    }
}

/**
 * @brief Chuyển số nguyên bất kỳ (`int`, `long long`, `__int128`, `int128`, `bigint`) sang `std::string`.
 */
template <typename Tp>
requires (
#ifdef __SIZEOF_INT128__
    !std::same_as<std::remove_cvref_t<Tp>, __int128> &&
    !std::same_as<std::remove_cvref_t<Tp>, unsigned __int128> &&
#endif
    true
)
inline std::string to_string(const Tp& x) {
    if constexpr (requires { x.to_string(); }) {
        return x.to_string();
    } else {
        return std::to_string(x);
    }
}

/**
 * @brief Trả về giá trị dương lớn nhất của kiểu số nguyên hữu hạn (hỗ trợ `__int128`, `ds::int128`).
 */
template <typename Tp>
constexpr Tp max_positive() noexcept {
    using base_t = std::remove_cvref_t<Tp>;
#ifdef __SIZEOF_INT128__
    if constexpr (std::same_as<base_t, __int128>) {
        return static_cast<__int128>((~static_cast<unsigned __int128>(0)) >> 1);
    } else if constexpr (std::same_as<base_t, unsigned __int128>) {
        return ~static_cast<unsigned __int128>(0);
    } else if constexpr (traits::is_int128_v<base_t>) {
        return base_t(static_cast<__int128>((~static_cast<unsigned __int128>(0)) >> 1));
    } else if constexpr (traits::is_uint128_v<base_t>) {
        return base_t(~static_cast<unsigned __int128>(0));
    }
#endif
    return std::numeric_limits<base_t>::max();
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
