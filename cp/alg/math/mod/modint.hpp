#include <optional>

#include "sqrt_mod.hpp"
#include "discrete_log.hpp"
#include "../../../traits/is_modint.hpp"

#ifndef CP_ALG_MATH_MOD_MODINT
#define CP_ALG_MATH_MOD_MODINT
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

template <typename Tp>
requires traits::modint<std::remove_cvref_t<Tp>>
std::optional<long long> log(const Tp& base, const Tp& x) {
    auto r = discrete_log<long long>(base.val(), x.val(), base.mod());
    return r == -1 ? std::nullopt : std::optional<long long>(r);
}

template <typename Tp, std::integral Int>
requires traits::modint<std::remove_cvref_t<Tp>>
std::optional<long long> log(const Tp& base, Int x) {
    return log(base, Tp(x));
}

template <std::integral Int, typename Tp>
requires traits::modint<std::remove_cvref_t<Tp>>
std::optional<long long> log(Int base, const Tp& x) {
    return log(Tp(base), x);
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
