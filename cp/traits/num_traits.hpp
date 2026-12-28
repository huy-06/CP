#include "is_bigint.hpp"
#include "is_float128.hpp"
#include "is_int128.hpp"
#include "type_traits.hpp"

#ifndef CP_TRAITS_NUM_TRAITS
#define CP_TRAITS_NUM_TRAITS
namespace cp {
namespace traits {

template <typename Tp>
inline constexpr bool is_int_like_v =
    !std::same_as<std::remove_cvref_t<Tp>, bool> &&
    (is_integral<std::remove_cvref_t<Tp>>::value ||
     is_int128_v<std::remove_cvref_t<Tp>> ||
     is_uint128_v<std::remove_cvref_t<Tp>> ||
     is_bigint_v<std::remove_cvref_t<Tp>>);

template <typename Tp>
concept int_like = is_int_like_v<Tp>;

template <typename Tp>
inline constexpr bool is_signed_int_like_v =
    is_signed_int<std::remove_cvref_t<Tp>>::value ||
    is_int128_v<std::remove_cvref_t<Tp>> ||
    is_bigint_v<std::remove_cvref_t<Tp>>;

template <typename Tp>
inline constexpr bool is_unsigned_int_like_v =
    is_unsigned_int<std::remove_cvref_t<Tp>>::value ||
    is_uint128_v<std::remove_cvref_t<Tp>>;

template <typename Tp>
inline constexpr bool is_float_like_v =
    std::is_floating_point_v<std::remove_cvref_t<Tp>> ||
    is_float128_v<std::remove_cvref_t<Tp>>
#ifdef __SIZEOF_FLOAT128__
    || std::is_same_v<std::remove_cvref_t<Tp>, __float128>
#endif
    ;

template <typename Tp>
concept float_like = is_float_like_v<Tp>;

} // namespace traits
} // namespace cp
#endif
