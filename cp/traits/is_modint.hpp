#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_MODINT
#define CP_TRAITS_IS_MODINT
namespace cp {
namespace traits {

template <typename Tp>
inline constexpr bool is_modint_v = false;

template <typename Tp>
concept modint = is_modint_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
