#include <cassert>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include "../arith/arithmetic.hpp"
#include "../../../ds/math/linalg/matrix.hpp"
#include "../../../ds/math/mod/is_modint.hpp"

#ifndef CP_ALG_MATH_LINALG_GAUSS
#define CP_ALG_MATH_LINALG_GAUSS

namespace cp {

namespace internal {

template <typename Tp>
constexpr bool gauss_needs_pivoting() noexcept {
    if constexpr (ds::modint<Tp>) {
        return false;
    } else if constexpr (std::is_floating_point_v<Tp>) {
        return true;
    } else if constexpr (requires { Tp::eps(); }) {
        return true;
    } else {
        return false;
    }
}

template <typename Tp>
int find_pivot_row(const ds::matrix<Tp>& mat, int start_row, int col) {
    int n = mat.num_rows();
    if constexpr (gauss_needs_pivoting<Tp>()) {
        int pivot = start_row;
        for (int r = start_row + 1; r < n; ++r) {
            if (alg::math::abs(mat(r, col)) > alg::math::abs(mat(pivot, col))) {
                pivot = r;
            }
        }
        return mat(pivot, col) == Tp(0) ? -1 : pivot;
    } else {
        for (int r = start_row; r < n; ++r) {
            if (mat(r, col) != Tp(0)) {
                return r;
            }
        }
        return -1;
    }
}

} // namespace internal

namespace alg {
namespace math {

/**
 * @brief Tính định thức (Determinant) của ma trận vuông `A` bằng phép khử Gauss.
 *
 * @tparam Tp Kiểu phần tử của ma trận (hỗ trợ cả `ds::modint` và kiểu số thực `double`/`real`).
 * @param mat Ma trận vuông kích thước `n x n`.
 * @return Giá trị `det(A)` (trả về `1` nếu ma trận `0 x 0`).
 * @note Độ phức tạp: `O(n^3)`.
 */
template <typename Tp>
Tp det(ds::matrix<Tp> mat) {
    assert(mat.num_rows() == mat.num_cols() && "Matrix must be square to compute determinant");
    int n = mat.num_rows();

    Tp res(1);
    for (int i = 0; i < n; ++i) {
        int pivot = internal::find_pivot_row(mat, i, i);
        if (pivot == -1) {
            return Tp(0);
        }

        if (pivot != i) {
            mat.swap_rows(i, pivot);
            res = -res;
        }

        res *= mat(i, i);
        Tp inv_val = alg::math::inv(mat(i, i));

        for (int r = i + 1; r < n; ++r) {
            if (mat(r, i) == Tp(0)) {
                continue;
            }
            Tp factor = mat(r, i) * inv_val;
            for (int c = i; c < n; ++c) {
                mat(r, c) -= factor * mat(i, c);
            }
        }
    }
    return res;
}

/**
 * @brief Tính hạng (Rank) của ma trận `A` kích thước `n x m` bằng phép khử Gauss.
 *
 * @tparam Tp Kiểu phần tử của ma trận.
 * @param mat Ma trận đầu vào kích thước `n x m`.
 * @return Số nguyên không âm là hạng của ma trận `A` (số hàng khác `0` sau khi đưa về dạng bậc thang).
 * @note Độ phức tạp: `O(n * m * min(n, m))`.
 */
template <typename Tp>
int rank(ds::matrix<Tp> mat) {
    int n = mat.num_rows();
    int m = mat.num_cols();

    int r = 0;
    for (int c = 0; c < m && r < n; ++c) {
        int pivot = internal::find_pivot_row(mat, r, c);
        if (pivot == -1) {
            continue;
        }

        mat.swap_rows(r, pivot);
        Tp inv_val = alg::math::inv(mat(r, c));

        for (int i = r + 1; i < n; ++i) {
            if (mat(i, c) == Tp(0)) {
                continue;
            }
            Tp factor = mat(i, c) * inv_val;
            for (int j = c; j < m; ++j) {
                mat(i, j) -= factor * mat(r, j);
            }
        }
        ++r;
    }
    return r;
}

/**
 * @brief Tính ma trận nghịch đảo `A^-1` của ma trận vuông `A` bằng Gauss-Jordan.
 *
 * @tparam Tp Kiểu phần tử của ma trận.
 * @param mat Ma trận vuông kích thước `n x n`.
 * @return `std::optional<ds::matrix<Tp>>` chứa `A^-1` nếu khả nghịch, hoặc `std::nullopt` nếu suy biến (`det(A) == 0`).
 * @note Độ phức tạp: `O(n^3)`.
 */
template <typename Tp>
std::optional<ds::matrix<Tp>> inv(ds::matrix<Tp> mat) {
    assert(mat.num_rows() == mat.num_cols() && "Matrix must be square to invert");
    int n = mat.num_rows();

    ds::matrix<Tp> res = ds::matrix<Tp>::identity(n);
    for (int i = 0; i < n; ++i) {
        int pivot = internal::find_pivot_row(mat, i, i);
        if (pivot == -1) {
            return std::nullopt;
        }

        if (pivot != i) {
            mat.swap_rows(i, pivot);
            res.swap_rows(i, pivot);
        }

        Tp factor = alg::math::inv(mat(i, i));
        for (int j = 0; j < n; ++j) {
            mat(i, j) *= factor;
            res(i, j) *= factor;
        }

        for (int r = 0; r < n; ++r) {
            if (r == i || mat(r, i) == Tp(0)) {
                continue;
            }
            Tp mul = mat(r, i);
            for (int j = 0; j < n; ++j) {
                mat(r, j) -= mul * mat(i, j);
                res(r, j) -= mul * res(i, j);
            }
        }
    }
    return res;
}

/**
 * @brief Giải hệ phương trình tuyến tính `A * x = b` bằng khử Gauss-Jordan.
 *
 * Đưa ma trận mở rộng `[A | b]` về dạng bậc thang rút gọn (RREF) để tìm nghiệm riêng
 * và hệ cơ sở không gian nghiệm thuần nhất (kernel) sao cho nghiệm tổng quát có dạng
 * `x = x_particular + c_1 * v_1 + ... + c_k * v_k`.
 *
 * @tparam Tp Kiểu phần tử của ma trận và vector vế phải.
 * @param mat Ma trận hệ số `A` kích thước `n x m`.
 * @param b Vector vế phải kích thước `n` (`b.size() == mat.num_rows()`).
 * @return Cặp `{particular, kernel}`:
 * - `particular` rỗng nếu hệ **vô nghiệm**.
 * - `particular` có kích thước `m` và `kernel` rỗng nếu hệ có **nghiệm duy nhất**.
 * - `particular` có kích thước `m` và `kernel` chứa `m - rank(A)` vector cơ sở nếu hệ có **vô số nghiệm**.
 * @note Độ phức tạp: `O(n * m * min(n, m))`.
 */
template <typename Tp>
std::pair<std::vector<Tp>, std::vector<std::vector<Tp>>> solve_linear_system(const ds::matrix<Tp>& mat, const std::vector<Tp>& b) {
    int n = mat.num_rows();
    int m = mat.num_cols();
    assert(static_cast<int>(b.size()) == n);

    ds::matrix<Tp> aug(n, m + 1);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            aug(i, j) = mat(i, j);
        }
        aug(i, m) = b[i];
    }

    std::vector<int> pivot_col(n, -1);
    int row = 0;

    for (int col = 0; col < m && row < n; ++col) {
        int pivot = internal::find_pivot_row(aug, row, col);
        if (pivot == -1) {
            continue;
        }

        aug.swap_rows(row, pivot);
        pivot_col[row] = col;

        Tp inv_val = alg::math::inv(aug(row, col));
        for (int j = col; j <= m; ++j) {
            aug(row, j) *= inv_val;
        }

        for (int r = 0; r < n; ++r) {
            if (r == row || aug(r, col) == Tp(0)) {
                continue;
            }
            Tp mult = aug(r, col);
            for (int j = col; j <= m; ++j) {
                aug(r, j) -= mult * aug(row, j);
            }
        }
        ++row;
    }

    for (int r = row; r < n; ++r) {
        if (aug(r, m) != Tp(0)) {
            return {{}, {}};
        }
    }

    std::vector<Tp> x(m, Tp(0));
    std::vector<bool> is_pivot(m, false);
    for (int r = 0; r < row; ++r) {
        x[pivot_col[r]] = aug(r, m);
        is_pivot[pivot_col[r]] = true;
    }

    std::vector<std::vector<Tp>> kernel;
    for (int c = 0; c < m; ++c) {
        if (!is_pivot[c]) {
            std::vector<Tp> v(m, Tp(0));
            v[c] = Tp(1);
            for (int r = 0; r < row; ++r) {
                v[pivot_col[r]] -= aug(r, c);
            }
            kernel.push_back(std::move(v));
        }
    }

    return {std::move(x), std::move(kernel)};
}

} // namespace math
} // namespace alg
} // namespace cp

#endif // CP_ALG_MATH_LINALG_GAUSS
