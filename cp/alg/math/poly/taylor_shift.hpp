#include <vector>

#include "../../../ds/math/mod/combinatorics.hpp"
#include "../../../ds/math/poly/polynomial.hpp"

#ifndef CP_ALG_MATH_POLY_TAYLOR_SHIFT
#define CP_ALG_MATH_POLY_TAYLOR_SHIFT

namespace cp {
namespace alg {
namespace math {

/**
 * @brief Dịch biến đa thức (Taylor Shift): tính `Q(x) = P(x + c)`.
 *
 * Biến đổi bằng tích chập sử dụng bảng giai thừa và nghịch đảo giai thừa từ `cp::ds::combinatorics<Tp>`:
 * `Q[k] = (1 / k!) * sum_{i >= k} (i! * P[i]) * (c^(i - k) / (i - k)!)`.
 *
 * @tparam Tp Kiểu hệ số của đa thức (ví dụ: `mont998244353`, `mint1000000007`, `double`).
 * @param p Đa thức gốc `P(x)`.
 * @param c Hằng số dịch biến.
 * @return Đa thức `Q(x) = P(x + c)`.
 * @note Độ phức tạp: `O(N log N)` với `N = p.size()`.
 */
template <typename Tp>
ds::polynomial<Tp> taylor_shift(const ds::polynomial<Tp>& p, Tp c) {
    if (p.empty() || c == Tp(0)) {
        return p;
    }
    int n = p.size();

    std::vector<Tp> a(n), b(n);
    Tp pow_c(1);
    for (int i = 0; i < n; ++i) {
        a[n - 1 - i] = p[i] * ds::combinatorics<Tp>::fact(i);
        b[i] = pow_c * ds::combinatorics<Tp>::inv_fact(i);
        pow_c *= c;
    }

    ds::polynomial<Tp> prod = ds::polynomial<Tp>(std::move(a)) * ds::polynomial<Tp>(std::move(b));

    std::vector<Tp> res(n);
    for (int i = 0; i < n; ++i) {
        res[i] = prod[n - 1 - i] * ds::combinatorics<Tp>::inv_fact(i);
    }
    return ds::polynomial<Tp>(std::move(res));
}

} // namespace math
} // namespace alg
} // namespace cp

#endif // CP_ALG_MATH_POLY_TAYLOR_SHIFT
