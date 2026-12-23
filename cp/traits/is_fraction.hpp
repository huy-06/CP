#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_FRACTION
#define CP_TRAITS_IS_FRACTION
namespace cp {
namespace traits {

template <typename Tp>
inline constexpr bool is_fraction_v = false;

template <typename Tp>
concept fraction = is_fraction_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
