#include <algorithm>
#include <cassert>
#include <initializer_list>
#include <iostream>
#include <ranges>
#include <utility>
#include <vector>

#ifndef CP_DS_MATH_LINALG_MATRIX
#define CP_DS_MATH_LINALG_MATRIX

namespace cp {
namespace ds {

/**
 * @brief Lớp Ma trận tổng quát lưu trữ phẳng (Flat 1D Row-Major Storage).
 *
 * Biểu diễn ma trận kích thước `n x m` trên kiểu phần tử `Tp`.
 * Lưu trữ liên tiếp trên một `std::vector<Tp>` để tối ưu cache khi nhân ma trận và khử Gauss.
 * Hỗ trợ truy cập phần tử qua `mat[i, j]` (C++23) hoặc `mat(i, j)` (C++20).
 *
 * @tparam Tp Kiểu phần tử của ma trận (ví dụ: `long long`, `double`, `mont998244353`).
 *
 * @note Các phép toán khử Gauss (`det`, `rank`, `inv`, `solve_linear_system`) được đặt
 *       tại `cp/alg/math/linalg/gauss.hpp`.
 *
 * ### Ví dụ sử dụng
 * ```cpp
 * using mint = cp::ds::mont998244353;
 * cp::ds::matrix<mint> A = {{1, 1}, {1, 0}};
 * auto P = A.pow(10); // Lũy thừa ma trận
 * ```
 */
template <typename Tp>
class matrix {
public:
    using value_type = Tp;

    /**
     * @brief Khởi tạo ma trận kích thước `n x m` với giá trị mặc định `val`.
     *
     * @param n Số hàng (`n >= 0`).
     * @param m Số cột (`m >= 0`).
     * @param val Giá trị điền ban đầu cho mọi ô.
     */
    matrix(int n = 0, int m = 0, const value_type& val = value_type())
        : n(std::max(0, n)), m(std::max(0, m)), a(static_cast<std::size_t>(this->n) * this->m, val) {}

    /**
     * @brief Khởi tạo ma trận từ mảng 2 chiều `std::vector<std::vector<value_type>>`.
     *
     * @param v Ma trận 2 chiều (mọi hàng phải có cùng độ dài).
     */
    matrix(const std::vector<std::vector<value_type>>& v)
        : n(static_cast<int>(v.size())), m(n ? static_cast<int>(v[0].size()) : 0) {
        a.reserve(static_cast<std::size_t>(n) * m);
        for (const auto& row : v) {
            assert(static_cast<int>(row.size()) == m);
            a.insert(a.end(), row.begin(), row.end());
        }
    }

    /**
     * @brief Khởi tạo ma trận từ danh sách khởi tạo lồng nhau `{{...}, {...}}`.
     *
     * @param v Danh sách các hàng của ma trận (mọi hàng phải có cùng độ dài).
     */
    matrix(std::initializer_list<std::initializer_list<value_type>> v)
        : n(static_cast<int>(v.size())), m(n ? static_cast<int>(v.begin()->size()) : 0) {
        a.reserve(static_cast<std::size_t>(n) * m);
        for (const auto& row : v) {
            assert(static_cast<int>(row.size()) == m);
            a.insert(a.end(), row.begin(), row.end());
        }
    }

    /// @brief Số hàng của ma trận.
    int num_rows() const noexcept { 
        return n;
    }

    /// @brief Số cột của ma trận.
    int num_cols() const noexcept {
        return m;
    }

    /// @brief Kiểm tra ma trận có rỗng (`n == 0` hoặc `m == 0`) hay không.
    bool empty() const noexcept {
        return n == 0 || m == 0;
    }

    /**
     * @brief Chuyển ma trận về dạng `std::vector<std::vector<value_type>>`.
     *
     * @return Bản sao 2 chiều chứa toàn bộ phần tử ma trận.
     */
    std::vector<std::vector<value_type>> data() const {
        std::vector<std::vector<value_type>> res(n, std::vector<value_type>(m));
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                res[i][j] = (*this)(i, j);
            }
        }
        return res;
    }

    /**
     * @brief Gán toàn bộ các ô của ma trận bằng giá trị `val`.
     *
     * @param val Giá trị cần điền.
     */
    void fill(const value_type& val) {
        std::ranges::fill(a, val);
    }

    /**
     * @brief Hoán đổi hai hàng `r1` và `r2` tại chỗ.
     *
     * @param r1 Chỉ số hàng thứ nhất (`0 <= r1 < num_rows()`).
     * @param r2 Chỉ số hàng thứ hai (`0 <= r2 < num_rows()`).
     */
    void swap_rows(int r1, int r2) {
        assert(0 <= r1 && r1 < n && 0 <= r2 && r2 < n);
        if (r1 == r2) return;
        int idx1 = r1 * m;
        int idx2 = r2 * m;
        for (int j = 0; j < m; ++j) {
            std::swap(a[idx1 + j], a[idx2 + j]);
        }
    }

    /// @brief Truy cập tham chiếu ô `(i, j)`.
    value_type& operator()(int i, int j) {
        assert(0 <= i && i < n && 0 <= j && j < m);
        return a[i * m + j];
    }

    /// @brief Đọc hằng giá trị ô `(i, j)`.
    const value_type& operator()(int i, int j) const {
        assert(0 <= i && i < n && 0 <= j && j < m);
        return a[i * m + j];
    }

    /// @brief Truy cập tham chiếu ô `(i, j)` theo cú pháp C++23 `mat[i, j]`.
    value_type& operator[](int i, int j) {
        return (*this)(i, j);
    }

    /// @brief Đọc hằng giá trị ô `(i, j)` theo cú pháp C++23 `mat[i, j]`.
    const value_type& operator[](int i, int j) const {
        return (*this)(i, j);
    }

    /**
     * @brief Tạo ma trận đơn vị `I_n` kích thước `n x n`.
     *
     * @param n Cấp của ma trận đơn vị (`n >= 0`).
     * @return Ma trận vuông kích thước `n x n` với đường chéo chính bằng `1` và phần còn lại bằng `0`.
     */
    static matrix identity(int n) {
        assert(n >= 0);
        matrix res(n, n, value_type(0));
        for (int i = 0; i < n; ++i) {
            res(i, i) = value_type(1);
        }
        return res;
    }

    /**
     * @brief Tính lũy thừa ma trận `A^k` bằng bình phương nhanh.
     *
     * @tparam Int Kiểu số nguyên của số mũ `k`.
     * @param k Số mũ nguyên không âm (`k >= 0`).
     * @return Ma trận `A^k` (yêu cầu ma trận vuông `n == m`).
     * @note Độ phức tạp: `O(n^3 log k)`.
     */
    template <typename Int>
    matrix pow(Int k) const {
        assert(n == m && "Matrix must be square to exponentiate");
        assert(k >= 0);
        matrix base = *this;
        matrix res = identity(n);
        while (k > 0) {
            if (k & 1) res *= base;
            if (k > 1) base *= base;
            k >>= 1;
        }
        return res;
    }

    /**
     * @brief Tính ma trận chuyển vị `A^T` (kích thước `m x n`).
     *
     * @return Ma trận chuyển vị thỏa `A^T(j, i) = A(i, j)`.
     * @note Độ phức tạp: `O(n * m)`.
     */
    matrix trans() const {
        matrix res(m, n);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                res(j, i) = (*this)(i, j);
            }
        }
        return res;
    }

    /// @brief Toán tử cộng một ngôi `+A`.
    matrix operator+() const { return *this; }

    /// @brief Toán tử đổi dấu `-A`.
    matrix operator-() const {
        matrix res = *this;
        for (auto& val : res.a) 
            val = -val;
        return res;
    }

    /// @brief Cộng dồn ma trận `A += B` (cùng kích thước `n x m`).
    matrix& operator+=(const matrix& rhs) {
        assert(n == rhs.n && m == rhs.m);
        for (std::size_t i = 0; i < a.size(); ++i) 
            a[i] += rhs.a[i];
        return *this;
    }

    /// @brief Trừ dồn ma trận `A -= B` (cùng kích thước `n x m`).
    matrix& operator-=(const matrix& rhs) {
        assert(n == rhs.n && m == rhs.m);
        for (std::size_t i = 0; i < a.size(); ++i) 
            a[i] -= rhs.a[i];
        return *this;
    }

    /// @brief Nhân ma trận với hằng số `A *= scalar`.
    matrix& operator*=(const value_type& rhs) {
        for (auto& val : a) 
            val *= rhs;
        return *this;
    }

    /**
     * @brief Nhân hai ma trận `A *= B` (`A` cỡ `n x m`, `B` cỡ `m x p` -> `n x p`).
     *
     * @note Độ phức tạp: `O(n * m * p)` với thứ tự vòng lặp tối ưu cache và bỏ qua phần tử `0`.
     */
    matrix& operator*=(const matrix& rhs) {
        assert(m == rhs.n && "Matrix dimension mismatch for multiplication");
        matrix res(n, rhs.m, value_type(0));
        for (int i = 0; i < n; ++i) {
            int lhs_row = i * m;
            int res_row = i * rhs.m;
            for (int k = 0; k < m; ++k) {
                if (a[lhs_row + k] == value_type(0)) {
                    continue;
                }
                const value_type& val = a[lhs_row + k];
                int rhs_row = k * rhs.m;
                for (int j = 0; j < rhs.m; ++j) {
                    res.a[res_row + j] += val * rhs.a[rhs_row + j];
                }
            }
        }
        return *this = std::move(res);
    }

    /// @brief Chia ma trận cho hằng số `A /= scalar`.
    matrix& operator/=(const value_type& rhs) {
        for (auto& val : a) val /= rhs;
        return *this;
    }

    /// @brief Cộng hai ma trận `lhs + rhs`.
    friend matrix operator+(matrix lhs, const matrix& rhs) { 
        return lhs += rhs;
    }

    /// @brief Trừ hai ma trận `lhs - rhs`.
    friend matrix operator-(matrix lhs, const matrix& rhs) {
        return lhs -= rhs;
    }

    /// @brief Nhân ma trận với hằng số `lhs * scalar`.
    friend matrix operator*(matrix lhs, const value_type& rhs) {
        return lhs *= rhs;
    }

    /// @brief Nhân hằng số với ma trận `scalar * rhs`.
    friend matrix operator*(const value_type& lhs, matrix rhs) {
        return rhs *= lhs;
    }

    /// @brief Nhân hai ma trận `lhs * rhs`.
    friend matrix operator*(matrix lhs, const matrix& rhs) {
        return lhs *= rhs;
    }

    /// @brief Chia ma trận cho hằng số `lhs / scalar`.
    friend matrix operator/(matrix lhs, const value_type& rhs) {
        return lhs /= rhs;
    }

    /// @brief So sánh bằng hai ma trận (C++20 tự sinh luôn `!=`).
    friend bool operator==(const matrix& lhs, const matrix& rhs) = default;

    /// @brief Xuất ma trận ra luồng `os` theo từng hàng.
    friend std::ostream& operator<<(std::ostream& os, const matrix& x) {
        for (int i = 0; i < x.n; ++i) {
            for (int j = 0; j < x.m; ++j) {
                os << x(i, j) << (j + 1 == x.m ? '\n' : ' ');
            }
        }
        return os;
    }

    /// @brief Nhập `n * m` phần tử của ma trận từ luồng `is` theo thứ tự từng hàng.
    friend std::istream& operator>>(std::istream& is, matrix& x) {
        for (auto& val : x.a) 
            is >> val;
        return is;
    }

private:
    int n, m;
    std::vector<value_type> a;
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_LINALG_MATRIX
