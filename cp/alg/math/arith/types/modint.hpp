#include <optional>

#include "../../mod/sqrt_mod.hpp"
#include "../../../../traits/is_modint.hpp"

#ifndef CP_ALG_MATH_ARITH_TYPES_MODINT
#define CP_ALG_MATH_ARITH_TYPES_MODINT
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
requires traits::modint<std::remove_cvref_t<Tp>>
constexpr Tp abs(const Tp& x) noexcept {
    return x;
}

template <typename Tp>
requires traits::modint<std::remove_cvref_t<Tp>>
constexpr Tp inv(const Tp& x) {
    return x.inv();
}

template <typename Tp, typename Exp>
requires (traits::modint<std::remove_cvref_t<Tp>> && std::is_integral_v<std::remove_cvref_t<Exp>>)
constexpr Tp pow(const Tp& base, Exp exp) {
    return base.pow(exp);
}

template <typename Tp>
requires traits::modint<std::remove_cvref_t<Tp>>
constexpr std::optional<Tp> sqrt(const Tp& x) {
    auto r = sqrt_mod(x.val(), x.mod());
    return r ? std::optional<Tp>(Tp(*r)) : std::nullopt;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
