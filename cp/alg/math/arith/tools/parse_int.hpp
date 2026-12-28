#include <cctype>
#include <cstddef>
#include <string>

#include "../../../../traits/make_unsigned.hpp"
#include "../../../../traits/num_traits.hpp"

#ifndef CP_ALG_MATH_ARITH_TOOLS_PARSE_INT
#define CP_ALG_MATH_ARITH_TOOLS_PARSE_INT
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Chuyển chuỗi thập phân (có thể kèm dấu) sang kiểu `int_like`.
 */
template <typename Tp>
inline Tp parse_int(const std::string& s) {
    using base_t = std::remove_cvref_t<Tp>;
    if constexpr (traits::is_bigint_v<base_t>) {
        return base_t(s);
    } else if constexpr (traits::is_int128_v<base_t> || traits::is_uint128_v<base_t>) {
        return base_t(s.c_str());
    } else {
        std::size_t i = 0;
        bool neg = false;
        if (i < s.size() && (s[i] == '-' || s[i] == '+')) {
            neg = (s[i] == '-');
            ++i;
        }
        using uint_t = traits::make_unsigned_t<base_t>;
        uint_t u = 0;
        for (; i < s.size() && std::isdigit(static_cast<unsigned char>(s[i])); ++i) {
            u = u * uint_t(10) + static_cast<uint_t>(s[i] - '0');
        }
        if constexpr (traits::is_signed_int<base_t>::value) {
            return neg ? static_cast<base_t>(uint_t(0) - u) : static_cast<base_t>(u);
        } else {
            return static_cast<base_t>(u);
        }
    }
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
