#include <algorithm>

#ifndef CP_ALG_MATH_NUM_EUCLID
#define CP_ALG_MATH_NUM_EUCLID
namespace cp {
namespace alg {
namespace math {

template <typename Tp>
constexpr Tp gcd(Tp a, Tp b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;

    while (b != 0) {
        a %= b;
        std::swap(a, b);
    }

    return a;
}

template <typename Tp>
constexpr Tp lcm(Tp a, Tp b) {
    if (!a || !b) return 0;
    Tp res = a / gcd(a, b) * b;
    return res < 0 ? -res : res;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif