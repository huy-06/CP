#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_INT128
#define CP_TRAITS_IS_INT128
namespace cp {

namespace internal {

template <typename Tp>
class base128;

} // namespace internal

namespace traits {

template <typename Tp>
inline constexpr bool is_int128_v = false;

template <typename Tp>
inline constexpr bool is_uint128_v = false;

#ifdef __SIZEOF_INT128__
template <>
inline constexpr bool is_int128_v<internal::base128<__int128>> = true;

template <>
inline constexpr bool is_uint128_v<internal::base128<unsigned __int128>> = true;
#endif

template <typename Tp>
concept int128 = is_int128_v<std::remove_cvref_t<Tp>>;

template <typename Tp>
concept uint128 = is_uint128_v<std::remove_cvref_t<Tp>>;

} // namespace traits

} // namespace cp
#endif
