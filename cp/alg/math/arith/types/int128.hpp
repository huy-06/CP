#include <algorithm>
#include <cctype>

#include "../../../../ds/math/arith/int128.hpp"
#include "../../../../traits/is_int128.hpp"

#ifndef CP_ALG_MATH_ARITH_TYPES_INT128
#define CP_ALG_MATH_ARITH_TYPES_INT128
namespace cp {
namespace alg {
namespace math {

#ifdef __SIZEOF_INT128__
inline __int128 stoi128(const std::string& str) {
    size_t pos = 0;
    while (pos < str.size() && std::isspace(static_cast<unsigned char>(str[pos]))) {
        ++pos;
    }

    bool negative = false;
    if (pos < str.size() && (str[pos] == '-' || str[pos] == '+')) {
        if (str[pos] == '-') negative = true;
        ++pos;
    }

    __int128 value = 0;
    while (pos < str.size() && std::isdigit(static_cast<unsigned char>(str[pos]))) {
        value = value * 10 + (str[pos] - '0');
        ++pos;
    }

    return negative ? -value : value;
}

inline std::string to_string(unsigned __int128 value) {
    if (value == 0) return "0";
    std::string str;
    while (value > 0) {
        str.push_back(static_cast<char>('0' + static_cast<int>(value % 10)));
        value /= 10;
    }
    std::reverse(str.begin(), str.end());
    return str;
}

inline std::string to_string(__int128 value) {
    if (value == 0) return "0";
    bool negative = (value < 0);
    unsigned __int128 u = negative
        ? static_cast<unsigned __int128>(0) - static_cast<unsigned __int128>(value)
        : static_cast<unsigned __int128>(value);
    std::string str = to_string(u);
    if (negative) str.insert(str.begin(), '-');
    return str;
}

template <typename Tp>
requires (std::same_as<std::remove_cvref_t<Tp>, __int128> || std::same_as<std::remove_cvref_t<Tp>, unsigned __int128>)
constexpr Tp max_positive() noexcept {
    if constexpr (std::same_as<std::remove_cvref_t<Tp>, __int128>) {
        return static_cast<__int128>((~static_cast<unsigned __int128>(0)) >> 1);
    } else {
        return ~static_cast<unsigned __int128>(0);
    }
}
#endif

constexpr ds::int128 abs(const ds::int128& x) noexcept {
    return (x < ds::int128(0)) ? -x : x;
}

constexpr ds::uint128 abs(const ds::uint128& x) noexcept {
    return x;
}

constexpr ds::uint128 uabs(const ds::int128& x) noexcept {
    ds::uint128 u = static_cast<ds::uint128>(x);
    if (x < ds::int128(0)) {
        u = ds::uint128(0) - u;
    }
    return u;
}

constexpr ds::uint128 uabs(const ds::uint128& x) noexcept {
    return x;
}

constexpr int sign(const ds::int128& x) noexcept {
    if (x > ds::int128(0)) {
        return 1;
    }
    if (x < ds::int128(0)) {
        return -1;
    }
    return 0;
}

constexpr int sign(const ds::uint128& x) noexcept {
    return x > ds::uint128(0) ? 1 : 0;
}

constexpr bool iszero(const ds::int128& x) noexcept { 
    return x == ds::int128(0);
}

constexpr bool iszero(const ds::uint128& x) noexcept { 
    return x == ds::uint128(0); 
}

constexpr bool is_negative(const ds::int128& x) noexcept { 
    return x < ds::int128(0); 
}

constexpr bool is_negative(const ds::uint128&) noexcept { 
    return false; 
}

constexpr ds::int128 negate(const ds::int128& x) noexcept { 
    return -x; 
}

constexpr ds::uint128 negate(const ds::uint128& x) noexcept { 
    return -x; 
}

constexpr ds::int128 round(const ds::int128& x) noexcept { 
    return x; 
}

constexpr ds::uint128 round(const ds::uint128& x) noexcept { 
    return x; 
}

template <typename Tp>
requires (traits::int128<std::remove_cvref_t<Tp>> || traits::uint128<std::remove_cvref_t<Tp>>)
constexpr Tp isqrt(const Tp& n) {
    if (n <= Tp(1)) {
        return n < Tp(0) ? Tp(0) : n;
    }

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
}

inline long double to_long_double(const ds::int128& x) noexcept {
    return static_cast<long double>(x.val());
}

inline long double to_long_double(const ds::uint128& x) noexcept {
    return static_cast<long double>(x.val());
}

inline std::string to_string(const ds::int128& x) {
    return x.to_string();
}

inline std::string to_string(const ds::uint128& x) {
    return x.to_string();
}

template <typename Tp>
requires (traits::is_int128_v<std::remove_cvref_t<Tp>> || traits::is_uint128_v<std::remove_cvref_t<Tp>>)
constexpr Tp max_positive() noexcept {
#ifdef __SIZEOF_INT128__
    if constexpr (traits::is_int128_v<std::remove_cvref_t<Tp>>) {
        return Tp(static_cast<__int128>((~static_cast<unsigned __int128>(0)) >> 1));
    } else {
        return Tp(~static_cast<unsigned __int128>(0));
    }
#endif
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
