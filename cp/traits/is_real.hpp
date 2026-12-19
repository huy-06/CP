#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_REAL
#define CP_TRAITS_IS_REAL
namespace cp {
namespace traits {

template <typename Tp>
inline constexpr bool is_real_v = false;

template <typename Tp>
concept real = is_real_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
