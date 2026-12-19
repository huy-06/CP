#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_INT128
#define CP_TRAITS_IS_INT128
namespace cp {
namespace traits {

template <typename Tp>
inline constexpr bool is_int128_v = false;

template <typename Tp>
inline constexpr bool is_uint128_v = false;

template <typename Tp>
concept int128 = is_int128_v<std::remove_cvref_t<Tp>>;

template <typename Tp>
concept uint128 = is_uint128_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
