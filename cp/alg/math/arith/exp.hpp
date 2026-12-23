#include <cmath>
#include <concepts>
#include <type_traits>

#include "../../../traits/is_fraction.hpp"
#include "../../../traits/is_real.hpp"

#ifndef CP_ALG_MATH_ARITH_EXP
#define CP_ALG_MATH_ARITH_EXP
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Hàm mũ tự nhiên `e^x`.
 */
template <typename Tp>
constexpr auto exp(const Tp& x) {
    if constexpr (traits::fraction<Tp>) {
        return Tp::from_float(std::exp(static_cast<long double>(x)));
    } else if constexpr (traits::real<Tp>) {
        return Tp(std::exp(x.val()));
    } else if constexpr (std::is_arithmetic_v<Tp>) {
        return std::exp(x);
    } else {
        static_assert(!sizeof(Tp), "alg::math::exp: unsupported type");
    }
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
