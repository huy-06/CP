#include <optional>
#include "pow_mod.hpp"

#ifndef CP_ALG_MATH_MOD_SQRT_MOD
#define CP_ALG_MATH_MOD_SQRT_MOD
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Tính căn bậc hai modulo `p` (Tonelli–Shanks) sao cho `r^2 ≡ a (mod p)`.
 *
 * Yêu cầu `p` là số nguyên tố. Trả về `std::nullopt` nếu `a` không phải là số dư bậc hai modulo `p`.
 */
template <typename Tp>
constexpr std::optional<Tp> sqrt_mod(Tp a, Tp p) {
    a = safe_mod(a, p);
    if (a == 0) {
        return Tp(0);
    }
    if (p == 2) {
        return a;
    }
    if (pow_mod(a, (p - 1) / 2, p) != 1) {
        return std::nullopt;
    }
    if (p % 4 == 3) {
        return pow_mod(a, (p + 1) / 4, p);
    }

    Tp s = 0;
    Tp q = p - 1;
    while ((q & 1) == 0) {
        q >>= 1;
        ++s;
    }

    Tp z = 2;
    while (pow_mod(z, (p - 1) / 2, p) == 1) {
        ++z;
    }

    Tp c = pow_mod(z, q, p);
    Tp r = pow_mod(a, (q + 1) / 2, p);
    Tp t = pow_mod(a, q, p);
    Tp m = s;

    while (t != 1) {
        Tp i = 1;
        Tp tmp = safe_mul(t, t, p);

        while (tmp != 1) {
            tmp = safe_mul(tmp, tmp, p);
            ++i;
        }

        Tp b = c;
        for (Tp j = 0; j < m - i - 1; ++j) {
            b = safe_mul(b, b, p);
        }

        m = i;
        c = safe_mul(b, b, p);
        t = safe_mul(t, c, p);
        r = safe_mul(r, b, p);
    }

    return r;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
