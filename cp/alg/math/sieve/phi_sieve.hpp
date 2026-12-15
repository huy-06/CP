#include "prime_sieve.hpp"

#ifndef CP_ALG_MATH_SIEVE_PHI_SIEVE
#define CP_ALG_MATH_SIEVE_PHI_SIEVE
namespace cp {
namespace alg {
namespace math {

std::vector<int> phi_sieve(int n = 1000000) {
    const std::vector<int>& minp = prime_sieve(n).first;
    std::vector<int> phi(n + 1, 0);

    if (n >= 1) phi[1] = 1;
    for (int i = 2; i <= n; ++i) {
        int p = minp[i];
        int m = i / p;
        if (m % p == 0) {
            phi[i] = phi[m] * p;
        } else {
            phi[i] = phi[m] * (p - 1);
        }
    }
    
    return phi;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif