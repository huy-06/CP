#include "prime_sieve.hpp"

#ifndef CP_ALG_MATH_SIEVE_MOBIUS_SIEVE
#define CP_ALG_MATH_SIEVE_MOBIUS_SIEVE
namespace cp {
namespace alg {
namespace math {

std::vector<int> mobius_sieve(int n = 1000000) {
    const std::vector<int>& minp = prime_sieve(n).first;
    std::vector<int> mu(n + 1, 0);

    if (n >= 1) mu[1] = 1;
    for (int i = 2; i <= n; ++i) {
        int p = minp[i];
        int m = i / p;
        if (m % p == 0) {
            mu[i] = 0;
        } else {
            mu[i] = -mu[m];
        }
    }

    return mu;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif