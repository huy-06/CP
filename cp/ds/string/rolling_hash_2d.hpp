#include "../math/algebra/polyhash.hpp"

#ifndef CP_DS_STRING_ROLLING_HASH_2D
#define CP_DS_STRING_ROLLING_HASH_2D

namespace cp {
namespace ds {

/// @brief Cấu trúc Rolling Hash 2D cho ma trận/lưới 2 chiều.
/// @tparam mint Kiểu số học modulo (mặc định: montgomery_modint<(1ULL << 61) - 1>).
template <traits::modint mint = montgomery_modint<(1ULL << 61) - 1>>
class basic_rolling_hash_2d {
    using row_context = basic_polyhash<mint, 1>;
    using col_context = basic_polyhash<mint, 2>;

public:
    using value_type = mint;

    /// @brief Khởi tạo rolling_hash_2d rỗng (0 x 0).
    basic_rolling_hash_2d() : _n(0), _m(0), _pref(1, value_type(0)) {}

    /// @brief Khởi tạo rolling_hash_2d từ ma trận (vector<string>, vector<vector<int>>, ...).
    template <typename Matrix>
    explicit basic_rolling_hash_2d(const Matrix& a) {
        init(a);
    }

    /// @brief Xây dựng bảng tiền tố hash 2D trong O(N * M).
    template <typename Matrix>
    void init(const Matrix& a) {
        _n = static_cast<int>(a.size());
        _m = (_n == 0) ? 0 : static_cast<int>(a[0].size());

        value_type br = base_r();
        value_type bc = base_c();
        value_type brc = br * bc;
        row_context::prepare_pow(_n);
        col_context::prepare_pow(_m);

        _pref.assign(static_cast<size_t>(_n + 1) * (_m + 1), value_type(0));
        for (int i = 0; i < _n; ++i) {
            assert(static_cast<int>(a[i].size()) == _m);
            for (int j = 0; j < _m; ++j) {
                value_type res = get_pref(i, j + 1) * br
                               + get_pref(i + 1, j) * bc
                               - get_pref(i, j) * brc
                               + to_value(a[i][j]);
                set_pref(i + 1, j + 1, res);
            }
        }
    }

    /// @brief Xóa dữ liệu về ma trận rỗng.
    void clear() {
        _n = _m = 0;
        _pref.assign(1, value_type(0));
    }

    [[nodiscard]] int num_rows() const noexcept {
        return _n;
    }

    [[nodiscard]] int num_cols() const noexcept {
        return _m;
    }

    bool empty() const noexcept {
        return _n == 0 || _m == 0;
    }

    /// @brief Lấy hash hình chữ nhật [xs, xe) x [ys, ye) (0-based) trong O(1).
    value_type rect(int xs, int ys, int xe, int ye) const {
        assert(0 <= xs && xs <= xe && xe <= _n);
        assert(0 <= ys && ys <= ye && ye <= _m);
        if (xs == xe || ys == ye)
            return value_type(0);

        value_type pr = pow_r(xe - xs);
        value_type pc = pow_c(ye - ys);
        return get_pref(xe, ye)
             - get_pref(xs, ye) * pr
             - get_pref(xe, ys) * pc
             + get_pref(xs, ys) * (pr * pc);
    }

    /// @brief Cú pháp viết tắt của rect(xs, ys, xe, ye).
    value_type operator()(int xs, int ys, int xe, int ye) const {
        return rect(xs, ys, xe, ye);
    }

    /// @brief Lấy hash của toàn bộ ma trận [0, num_rows) x [0, num_cols).
    value_type all() const {
        return rect(0, 0, _n, _m);
    }

    /// @brief Tính nhanh hash 2D của ma trận mẫu mà không cần cấp phát bảng _pref.
    template <typename Matrix>
    static value_type of(const Matrix& a) {
        int n = static_cast<int>(a.size());
        if (n == 0)
            return value_type(0);

        int m = static_cast<int>(a[0].size());
        if (m == 0)
            return value_type(0);

        value_type br = base_r();
        value_type bc = base_c();
        value_type res(0);
        for (int i = 0; i < n; ++i) {
            assert(static_cast<int>(a[i].size()) == m);
            value_type row_h(0);
            for (int j = 0; j < m; ++j) {
                row_h = row_h * bc + to_value(a[i][j]);
            }
            res = res * br + row_h;
        }
        return res;
    }

    /// @brief Cơ số theo chiều hàng.
    static value_type base_r() {
        return row_context::base();
    }

    /// @brief Cơ số theo chiều cột (luôn khác base_r).
    static value_type base_c() {
        return col_context::base(base_r());
    }

    /// @brief Tính base_r^k.
    static value_type pow_r(long long k) {
        return row_context::pow(k);
    }

    /// @brief Tính base_c^k.
    static value_type pow_c(long long k) {
        base_c();
        return col_context::pow(k);
    }

private:
    int _n, _m;
    std::vector<value_type> _pref;

    template <typename Tp>
    static constexpr value_type to_value(const Tp& x) {
        if constexpr (std::same_as<std::remove_cvref_t<Tp>, char>) {
            return value_type(static_cast<unsigned char>(x));
        } else {
            return value_type(x);
        }
    }

    inline void set_pref(int i, int j, value_type val) {
        _pref[static_cast<size_t>(i) * (_m + 1) + j] = val;
    }

    inline value_type get_pref(int i, int j) const {
        return _pref[static_cast<size_t>(i) * (_m + 1) + j];
    }
};

/// @brief Rolling Hash 2D mặc định dùng modulo 2^61 - 1.
using rolling_hash_2d = basic_rolling_hash_2d<>;

} // namespace ds
} // namespace cp

#endif