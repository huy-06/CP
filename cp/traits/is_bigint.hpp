#include <concepts>
#include <type_traits>

#ifndef CP_TRAITS_IS_BIGINT
#define CP_TRAITS_IS_BIGINT
namespace cp {
namespace traits {

template <typename Tp>
inline constexpr bool is_bigint_v = false;

template <typename Tp>
concept bigint = is_bigint_v<std::remove_cvref_t<Tp>>;

} // namespace traits
} // namespace cp
#endif
