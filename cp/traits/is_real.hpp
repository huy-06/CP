#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_REAL
#define CP_TRAITS_IS_REAL
namespace cp {

namespace ds {

template <auto EPS>
class real;

} // namespace ds

namespace traits {

template <typename Tp>
inline constexpr bool is_real_v = false;

template <auto EPS>
inline constexpr bool is_real_v<ds::real<EPS>> = true;

template <typename Tp>
concept real = is_real_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
