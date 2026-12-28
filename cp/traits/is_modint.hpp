#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_MODINT
#define CP_TRAITS_IS_MODINT
namespace cp {

namespace ds {

template <unsigned long long MOD>
class static_modint;

template <typename Tp, int Id>
class dynamic_modint;

template <unsigned long long MOD>
class montgomery_modint;

} // namespace ds

namespace traits {

template <typename Tp>
inline constexpr bool is_modint_v = false;

template <unsigned long long MOD>
inline constexpr bool is_modint_v<ds::static_modint<MOD>> = true;

template <typename Tp, int Id>
inline constexpr bool is_modint_v<ds::dynamic_modint<Tp, Id>> = true;

template <unsigned long long MOD>
inline constexpr bool is_modint_v<ds::montgomery_modint<MOD>> = true;

template <typename Tp>
concept modint = is_modint_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
