#include <type_traits>

#ifndef CP_TRAITS_TYPE_TRAITS
#define CP_TRAITS_TYPE_TRAITS
namespace cp {
namespace traits {

#ifdef __SIZEOF_INT128__
template <class T>
using is_signed_int128 =
    typename std::conditional<std::is_same<T, __int128_t>::value
                                || std::is_same<T, __int128>::value,
                              std::true_type,
                              std::false_type>::type;

template <class T>
using is_unsigned_int128 =
    typename std::conditional<std::is_same<T, __uint128_t>::value
                                || std::is_same<T, unsigned __int128>::value,
                              std::true_type,
                              std::false_type>::type;

template <class T>
using make_unsigned_int128 =
    typename std::conditional<std::is_same<T, __int128_t>::value,
                              __uint128_t,
                              unsigned __int128>;
#else
template <class T>
using is_signed_int128 = std::false_type;

template <class T>
using is_unsigned_int128 = std::false_type;
#endif

template <class T>
using is_integral =
    typename std::conditional<std::is_integral<T>::value
                                || is_signed_int128<T>::value
                                || is_unsigned_int128<T>::value,
                              std::true_type,
                              std::false_type>::type;

template <class T>
using is_signed_int =
    typename std::conditional<(is_integral<T>::value && std::is_signed<T>::value)
                                || is_signed_int128<T>::value,
                              std::true_type,
                              std::false_type>::type;

template <class T>
using is_unsigned_int =
    typename std::conditional<(is_integral<T>::value && std::is_unsigned<T>::value)
                                || is_unsigned_int128<T>::value,
                              std::true_type,
                              std::false_type>::type;

template <typename Tp>
using enable_if_signed_int =
    typename std::enable_if<is_signed_int<Tp>::value>::type;

template <typename Tp>
using enable_if_unsigned_int =
    typename std::enable_if<is_unsigned_int<Tp>::value>::type;

template <typename Tp, bool Native = is_integral<std::remove_cvref_t<Tp>>::value>
struct make_wider {
    using type = std::remove_cvref_t<Tp>;
};

template <typename Tp>
struct make_wider<Tp, true> {
    using T = std::remove_cvref_t<Tp>;
    static constexpr bool is_sig = is_signed_int<T>::value;
    using type = std::conditional_t<
        (sizeof(T) < sizeof(long long)),
        std::conditional_t<is_sig, long long, unsigned long long>,
#ifdef __SIZEOF_INT128__
        std::conditional_t<
            (sizeof(T) == sizeof(long long)),
            std::conditional_t<is_sig, __int128, unsigned __int128>,
            T>
#else
        T
#endif
    >;
};

template <typename Tp>
using make_wider_t = typename make_wider<Tp>::type;

template <typename Tp>
inline constexpr bool has_wider_type_v =
    is_integral<std::remove_cvref_t<Tp>>::value &&
    (sizeof(make_wider_t<Tp>) >= 2 * sizeof(std::remove_cvref_t<Tp>));

} // namespace traits
} // namespace cp
#endif
