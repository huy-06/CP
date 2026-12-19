#include <functional>
#include <vector>
#include "factorize.hpp"

#ifndef CP_ALG_MATH_NUM_DIVISORS
#define CP_ALG_MATH_NUM_DIVISORS
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
constexpr std::vector<Tp> divisors(Tp n) {
    if (x <= 0) {
        return {};
    }

    const auto facts = factorize(x);

    std::size_t tot = 1;
    for (const auto& [p, e] : facts) {
        tot *= e + 1;
    }

    std::vector<Tp> divs;
    divs.reserve(tot);
    divs.push_back(1);

    for (const auto& [p, e] : facts) {
        const std::size_t siz = divs.size();

        Tp t = 1;
        for (int i = 0; i < e; ++i) {
            t *= p;
            for (std::size_t j = 0; j < siz; ++j) {
                divs.push_back(divs[j] * t);
            }
        }
    }
    std::sort(divs.begin(), divs.end());

    return divs;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif