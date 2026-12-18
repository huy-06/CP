#include <cassert>

#include "taylor_shift.hpp"
#include "../../../ds/math/poly/polynomial.hpp"

#ifndef CP_ALG_MATH_POLY_STIRLING
#define CP_ALG_MATH_POLY_STIRLING

namespace cp {
namespace alg {
namespace math {

/**
 * @brief Tính đa thức sinh số Stirling loại 1 không dấu (Rising Factorial Polynomial).
 *
 * Tính `P(x) = x(x + 1)(x + 2)...(x + n - 1) = sum_{k=0}^n c(n, k) x^k`,
 * trong đó hệ số `[x^k] P(x)` chính là số Stirling loại 1 không dấu `c(n, k)`
 * (số hoán vị `n` phần tử gồm đúng `k` chu trình rời nhau).
 *
 * @tparam Tp Kiểu hệ số của đa thức (ví dụ: `mont998244353`, `mint1000000007`, `long long`).
 * @param n Số nguyên không âm (`n >= 0`).
 * @return Đa thức `ds::polynomial<Tp>` bậc `n` với hệ số bậc `k` là `c(n, k)`.
 * @note Độ phức tạp: `O(n log n)`.
 */
template <typename Tp>
ds::polynomial<Tp> stirling_first(int n) {
    assert(n >= 0);
    if (n == 0) {
        return ds::polynomial<Tp>({Tp(1)});
    }
    if (n == 1) {
        return ds::polynomial<Tp>({Tp(0), Tp(1)});
    }

    if (n & 1) {
        return stirling_first<Tp>(n - 1) * ds::polynomial<Tp>({Tp(n - 1), Tp(1)});
    }

    int m = n >> 1;
    ds::polynomial<Tp> p = stirling_first<Tp>(m);
    return p * taylor_shift(p, Tp(m));
}

} // namespace math
} // namespace alg
} // namespace cp

#endif // CP_ALG_MATH_POLY_STIRLING
