#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_FLOAT128
#define CP_TRAITS_IS_FLOAT128
namespace cp {
namespace traits {

template <typename Tp>
inline constexpr bool is_float128_v = false;

template <typename Tp>
concept float128 = is_float128_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
