#include <cassert>
#include <concepts>
#include <vector>

#include "../arith/builtin/arith.hpp"
#include "../arith/types/modint.hpp"
#include "../../../ds/math/mod/combinatorics.hpp"

#ifndef CP_ALG_MATH_POLY_LAGRANGE
#define CP_ALG_MATH_POLY_LAGRANGE

namespace cp {
namespace alg {
namespace math {

/**
 * @brief Nội suy Lagrange tại một điểm `val` từ tập điểm bất kỳ `(x[i], y[i])`.
 *
 * Tìm giá trị `P(val)` của đa thức bậc `< n` đi qua `n` điểm `(x[i], y[i])`
 * (các giá trị `x[i]` đôi một phân biệt).
 *
 * @tparam Tp Kiểu giá trị của tọa độ và kết quả.
 * @param x Danh sách hoành độ mẫu (đôi một phân biệt).
 * @param y Danh sách tung độ tương ứng (`x.size() == y.size()`).
 * @param val Điểm cần tính giá trị `P(val)`.
 * @return Giá trị `P(val)` (trả về `0` nếu danh sách rỗng).
 * @note Độ phức tạp: `O(N^2)` với `N = x.size()`.
 */
template <typename Tp>
Tp lagrange(const std::vector<Tp>& x, const std::vector<Tp>& y, const Tp& val) {
    int n = static_cast<int>(x.size());
    assert(n == static_cast<int>(y.size()));

    if (n == 0) {
        return Tp(0);
    }

    Tp ans(0);
    for (int i = 0; i < n; ++i) {
        if (val == x[i]) {
            return y[i];
        }
        Tp num(1), den(1);
        for (int j = 0; j < n; ++j) {
            if (i != j) {
                num *= (val - x[j]);
                den *= (x[i] - x[j]);
            }
        }
        ans += y[i] * num * inv(den);
    }
    return ans;
}

/**
 * @brief Nội suy Lagrange nhanh tại điểm `val` khi các điểm mẫu liên tiếp `x_i = 0, 1, ..., n - 1`.
 *
 * Cho biết trước `y[i] = P(i)` với `i = 0 .. n - 1` (đa thức `P` có bậc `< n`),
 * tính nhanh giá trị `P(val)` bằng tích tiền tố, hậu tố và nghịch đảo giai thừa từ `combinatorics<Tp>`.
 *
 * @tparam Tp Kiểu giá trị của bảng `y` (ví dụ: `mont998244353`, `mint1000000007`, `double`).
 * @tparam Int Kiểu tham số điểm cần tính `val` (mặc định bằng `Tp`, hoặc số nguyên `long long`).
 * @param y Mảng giá trị tại `0, 1, ..., n - 1`.
 * @param val Điểm cần tính `P(val)`.
 * @return Giá trị `P(val)` (trả về `0` nếu `y` rỗng).
 * @note Độ phức tạp: `O(N)` khấu hao với `N = y.size()`.
 */
template <typename Tp, typename Int = Tp>
Tp lagrange(const std::vector<Tp>& y, const Int& val) {
    int n = static_cast<int>(y.size());
    if (n == 0) {
        return Tp(0);
    }
    if constexpr (std::integral<Int>) {
        if (val >= 0 && val < n) return y[static_cast<std::size_t>(val)];
    }

    Tp x(val);
    std::vector<Tp> pref(n), suff(n);

    pref[0] = x;
    for (int i = 1; i < n; ++i) {
        pref[i] = pref[i - 1] * (x - Tp(i));
    }

    suff[n - 1] = x - Tp(n - 1);
    for (int i = n - 2; i >= 0; --i) {
        suff[i] = suff[i + 1] * (x - Tp(i));
    }

    Tp ans(0);
    for (int i = 0; i < n; ++i) {
        Tp num = (i == 0 ? Tp(1) : pref[i - 1]) * (i == n - 1 ? Tp(1) : suff[i + 1]);
        Tp den = ds::combinatorics<Tp>::inv_fact(i) * ds::combinatorics<Tp>::inv_fact(n - 1 - i);
        if ((n - 1 - i) & 1) {
            den = -den;
        }
        ans += y[i] * num * den;
    }
    return ans;
}

} // namespace math
} // namespace alg
} // namespace cp

#endif // CP_ALG_MATH_POLY_LAGRANGE
