#include <bit>
#include <type_traits>

#ifndef CP_ALG_BIT_COUNTR_ZERO
#define CP_ALG_BIT_COUNTR_ZERO
namespace cp {
namespace alg {
namespace bit {

template <typename Tp>
requires std::is_integral_v<Tp> && (sizeof(Tp) <= 8)
constexpr int countr_zero(Tp x) {
    return std::countr_zero(static_cast<unsigned long long>(x));
}

#ifdef __SIZEOF_INT128__
template <typename Tp>
requires (std::is_same_v<Tp, __int128> || std::is_same_v<Tp, unsigned __int128>)
constexpr int countr_zero(Tp x) {
    unsigned __int128 u = static_cast<unsigned __int128>(x);
    unsigned long long low = static_cast<unsigned long long>(u);
    if (low != 0) {
        return std::countr_zero(low);
    }
    return 64 + std::countr_zero(static_cast<unsigned long long>(u >> 64));
}
#endif

template <typename Tp>
requires requires(Tp x) { x.val(); }
constexpr int countr_zero(Tp x) {
    unsigned long long low = static_cast<unsigned long long>(x.val());
    if (low != 0) {
        return std::countr_zero(low);
    }
    return 64 + std::countr_zero(static_cast<unsigned long long>(x.val() >> 64));
}

} // namespace bit
} // namespace alg
} // namespace cp
#endif
