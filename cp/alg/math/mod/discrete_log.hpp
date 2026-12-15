#include <numeric>
#include <cmath>
#include "pow_mod.hpp"
#include "../../../ds/hash/hash_map.hpp" 

#ifndef CP_ALG_MATH_MOD_DISCRETE_LOG
#define CP_ALG_MATH_MOD_DISCRETE_LOG
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
Tp discrete_log(Tp a, Tp b, Tp mod) {
    a = safe_mod(a, mod);
    b = safe_mod(b, mod);
    if (a == 0) return b == 0 ? 1 : -1;
    Tp k = 1, add = 0, g;
    while ((g = std::gcd(a, mod)) > 1) {
        if (b == k) return add;
        if (b % g) return -1;
        b /= g, mod /= g, ++add;
        k = safe_mul(k, a / g, mod);
    }
    Tp n = std::sqrt(mod) + 1;
    Tp an = pow_mod(a, n, mod);
    ds::hash_map<Tp, Tp> vals;
    for (Tp q = 0, cur = b; q <= n; ++q) {
        vals[cur] = q;
        cur = safe_mul(cur, a, mod);
    }
    for (Tp p = 1, cur = k; p <= n; ++p) {
        cur = safe_mul(cur, an, mod);
        auto it = vals.find(cur);
        if (it !=  vals.end()) {
            Tp ans = n * p - it->second + add;
            return ans;
        }
    }
    return -1;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif