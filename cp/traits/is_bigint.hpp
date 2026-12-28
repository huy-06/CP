#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_BIGINT
#define CP_TRAITS_IS_BIGINT
namespace cp {

namespace ds {

class bigint;

} // namespace ds

namespace traits {

template <typename Tp>
inline constexpr bool is_bigint_v = false;

template <>
inline constexpr bool is_bigint_v<ds::bigint> = true;

template <typename Tp>
concept bigint = is_bigint_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
