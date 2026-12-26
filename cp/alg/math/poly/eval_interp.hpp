#include <cassert>
#include <vector>

#include "../arith/builtin/arith.hpp"
#include "../arith/types/modint.hpp"
#include "../../../ds/math/poly/polynomial.hpp"

#ifndef CP_ALG_MATH_POLY_EVAL_INTERP
#define CP_ALG_MATH_POLY_EVAL_INTERP

namespace cp {

namespace internal {

template <typename Tp>
struct subproduct_tree {
    int m = 0;
    std::vector<ds::polynomial<Tp>> tree;

    explicit subproduct_tree(const std::vector<Tp>& xs)
        : m(static_cast<int>(xs.size())) {
        if (m == 0) return;
        tree.resize(4 * m);
        auto build = [&](auto& self, int v, int l, int r) -> void {
            if (l == r) {
                tree[v] = ds::polynomial<Tp>({-xs[l], Tp(1)});
                return;
            }
            int mid = l + (r - l) / 2;
            self(self, v * 2, l, mid);
            self(self, v * 2 + 1, mid + 1, r);
            tree[v] = tree[v * 2] * tree[v * 2 + 1];
        };
        build(build, 1, 0, m - 1);
    }

    std::vector<Tp> evaluate(const ds::polynomial<Tp>& p) const {
        if (m == 0) 
            return {};
        if (p.empty()) 
            return std::vector<Tp>(m, Tp(0));

        std::vector<Tp> res(m);
        auto dfs = [&](auto& self, int v, int l, int r, const ds::polynomial<Tp>& cur_p) -> void {
            ds::polynomial<Tp> rem = cur_p % tree[v];
            if (l == r) {
                res[l] = rem[0];
                return;
            }
            int mid = l + (r - l) / 2;
            self(self, v * 2, l, mid, rem);
            self(self, v * 2 + 1, mid + 1, r, rem);
        };
        dfs(dfs, 1, 0, m - 1, p);
        return res;
    }

    ds::polynomial<Tp> interpolate(const std::vector<Tp>& ys) const {
        assert(m == static_cast<int>(ys.size()));
        if (m == 0) 
            return ds::polynomial<Tp>();
        if (m == 1) 
            return ds::polynomial<Tp>({ys[0]});

        ds::polynomial<Tp> m_der = tree[1].derivative();
        std::vector<Tp> weights = evaluate(m_der);
        for (int i = 0; i < m; ++i) {
            weights[i] = ys[i] * alg::math::inv(weights[i]);
        }

        auto solve = [&](auto& self, int v, int l, int r) -> ds::polynomial<Tp> {
            if (l == r) {
                return ds::polynomial<Tp>({weights[l]});
            }
            int mid = l + (r - l) / 2;
            return self(self, v * 2, l, mid) * tree[v * 2 + 1]
                 + self(self, v * 2 + 1, mid + 1, r) * tree[v * 2];
        };
        return solve(solve, 1, 0, m - 1);
    }
};

} // namespace internal

namespace alg {
namespace math {

/**
 * @brief Tính đồng thời giá trị đa thức `P(x)` tại nhiều điểm `x_0, x_1, ..., x_{m-1}` (Multipoint Evaluation).
 *
 * Xây dựng cây tích các nhị thức `(x - x_i)` rồi chia để trị từ trên xuống bằng phép chia lấy dư `%`.
 *
 * @tparam Tp Kiểu hệ số của đa thức.
 * @param p Đa thức cần tính giá trị.
 * @param x Danh sách `m` điểm cần tính.
 * @return `std::vector<Tp>` kích thước `m`, phần tử thứ `i` là `P(x[i])`.
 * @note Độ phức tạp: `O(N log N + m log^2 m)` với `N = p.size()`.
 */
template <typename Tp>
std::vector<Tp> eval_multi(const ds::polynomial<Tp>& p, const std::vector<Tp>& x) {
    return internal::subproduct_tree<Tp>(x).evaluate(p);
}

/**
 * @brief Nội suy đa thức nhanh (Fast Polynomial Interpolation).
 *
 * Tìm đa thức `P(x)` bậc `< m` duy nhất đi qua `m` điểm `(x[i], y[i])`
 * (các hoành độ `x[i]` đôi một phân biệt). Dùng chung một cây tích duy nhất nên không phải dựng lại cây hai lần.
 *
 * @tparam Tp Kiểu hệ số của đa thức.
 * @param x Danh sách hoành độ mẫu (đôi một phân biệt).
 * @param y Danh sách tung độ tương ứng (`x.size() == y.size()`).
 * @return Đa thức `ds::polynomial<Tp>` bậc `< m` thỏa `P(x[i]) = y[i]` với mọi `i`.
 * @note Độ phức tạp: `O(m log^2 m)` với `m = x.size()`.
 */
template <typename Tp>
ds::polynomial<Tp> interpolate(const std::vector<Tp>& x, const std::vector<Tp>& y) {
    return internal::subproduct_tree<Tp>(x).interpolate(y);
}

} // namespace math
} // namespace alg
} // namespace cp

#endif // CP_ALG_MATH_POLY_EVAL_INTERP
