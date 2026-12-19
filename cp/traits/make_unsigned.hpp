#include <type_traits>

#ifndef CP_TRAITS_MAKE_UNSIGNED
#define CP_TRAITS_MAKE_UNSIGNED
namespace cp {
namespace traits {

template <typename Tp>
struct make_unsigned {
    using type = std::make_unsigned_t<Tp>;
};

#ifdef __SIZEOF_INT128__
template <>
struct make_unsigned<__int128> {
    using type = unsigned __int128;
};

template <>
struct make_unsigned<unsigned __int128> {
    using type = unsigned __int128;
};
#endif

template <typename Tp>
using make_unsigned_t = typename make_unsigned<Tp>::type;

} // namespace traits
} // namespace cp
#endif
