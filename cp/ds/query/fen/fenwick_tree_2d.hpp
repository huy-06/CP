#include <vector>
#include <cassert>
#include <concepts>
#include "../../../traits/group.hpp"

#ifndef CP_DS_QUERY_FEN_FENWICK_TREE_2D
#define CP_DS_QUERY_FEN_FENWICK_TREE_2D
namespace cp {
namespace ds {

/**
 * @brief Cấu trúc dữ liệu Fenwick Tree 2 Chiều tổng quát theo Monoid / Group.
 *
 * - Hỗ trợ `add` và `prefix_query` với mọi **Monoid giao hoán**.
 * - Hỗ trợ `rect_query`, `point_query`, `set` khi có nghịch đảo `inv` (**Group**).
 *
 * @tparam Info Kiểu phần tử `Tp` (tự hiểu là `add_group<Tp>`), struct monoid/group, hoặc `info` kèm hàm rời.
 * @tparam fop  (Tùy chọn) Hàm kết hợp `op(a, b)`.
 * @tparam fe   (Tùy chọn) Hàm trả về phần tử đơn vị `e()`.
 * @tparam finv (Tùy chọn) Hàm trả về phần tử nghịch đảo `inv(a)`.
 *
 * **Ví dụ:**
 * ```cpp
 * cp::ds::fenwick_tree_2d<long long> bit_sum(n, m);
 * cp::ds::fenwick_tree_2d<cp::ds::monoid::bit_xor<int>> bit_xor(n, m); // tự include monoid.hpp
 * ```
 */
template <
    typename Info,
    auto fop = nullptr,
    auto fe = nullptr,
    auto finv = nullptr
>
class fenwick_tree_2d {
public:
    using monoid_type = cp::traits::resolve_group_t<Info, fop, fe, finv>;
    using value_type = typename monoid_type::value_type;

    static_assert(cp::traits::commutative_monoid<monoid_type>,
                  "fenwick_tree_2d requires a commutative monoid.");

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return monoid_type::op(a, b);
    }

    static constexpr value_type e() {
        return monoid_type::e();
    }

    static constexpr value_type inv(const value_type& a)
        requires cp::traits::group<monoid_type>
    {
        return monoid_type::inv(a);
    }

    /// @brief Khởi tạo cây rỗng
    fenwick_tree_2d() : n(0), m(0) {}

    /// @brief Khởi tạo cây kích thước n x m, giá trị mặc định val (mặc định e())
    fenwick_tree_2d(int n, int m, const value_type& val = e()) {
        init(n, m, val);
    }

    /// @brief Khởi tạo cây từ mảng 2D có sẵn
    template <typename T>
    explicit fenwick_tree_2d(const std::vector<std::vector<T>>& data) {
        init(data);
    }

    /// @brief Cấp phát lại cây kích thước n x m với giá trị mặc định val trong O(N * M)
    void init(int n, int m, const value_type& val = e()) {
        this->n = n;
        this->m = m;
        if constexpr (std::equality_comparable<value_type>) {
            if (val == e()) {
                tree.assign(n * m, e());
                return;
            }
        }
        tree.assign(n * m, val);
        build_tree();
    }

    /// @brief Xây dựng lại cây từ mảng 2D có sẵn trong O(N * M)
    template <typename T>
    void init(const std::vector<std::vector<T>>& data) {
        n = static_cast<int>(data.size());
        if (n == 0) {
            m = 0;
            tree.clear();
            return;
        }

        m = static_cast<int>(data[0].size());
        tree.assign(n * m, e());
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                tree[i * m + j] = static_cast<value_type>(data[i][j]);
            }
        }
        build_tree();
    }

    /// @brief Kết hợp thêm `val` vào ô (x, y) (`a[x][y] = op(a[x][y], val)`)
    void add(int x, int y, const value_type& val) {
        assert(0 <= x && x < n);
        assert(0 <= y && y < m);

        for (int i = x + 1; i <= n; i += i & -i) {
            for (int j = y + 1; j <= m; j += j & -j) {
                int idx = (i - 1) * m + j - 1;
                tree[idx] = op(tree[idx], val);
            }
        }
    }

    /// @brief Gán giá trị `val` tại ô (x, y) (yêu cầu Group có `inv`)
    void set(int x, int y, const value_type& val)
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= x && x < n);
        assert(0 <= y && y < m);

        value_type cur = point_query(x, y);
        add(x, y, op(val, inv(cur)));
    }

    /// @brief Truy vấn tiền tố hình chữ nhật [0, x) x [0, y)
    value_type prefix_query(int x, int y) const {
        assert(0 <= x && x <= n);
        assert(0 <= y && y <= m);

        value_type ans = e();
        for (int i = x; i > 0; i -= i & -i) {
            for (int j = y; j > 0; j -= j & -j) {
                ans = op(ans, tree[(i - 1) * m + j - 1]);
            }
        }
        return ans;
    }

    /// @brief Lấy giá trị tại ô (x, y) (yêu cầu Group có `inv`)
    value_type point_query(int x, int y) const
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= x && x < n);
        assert(0 <= y && y < m);

        return rect_query(x, y, x + 1, y + 1);
    }

    /// @brief Truy vấn hình chữ nhật [xs, xe) x [ys, ye) (yêu cầu Group có `inv`)
    value_type rect_query(int xs, int ys, int xe, int ye) const
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= xs && xs <= xe && xe <= n);
        assert(0 <= ys && ys <= ye && ye <= m);
        if (xs == xe || ys == ye) return e();

        value_type pos = op(prefix_query(xe, ye), prefix_query(xs, ys));
        value_type neg = op(prefix_query(xs, ye), prefix_query(xe, ys));
        return op(pos, inv(neg));
    }

    /// @brief Truy vấn trên toàn bộ bảng [0, n) x [0, m)
    value_type all_query() const {
        return prefix_query(n, m);
    }

private:
    int n, m;
    std::vector<value_type> tree;

    void build_tree() {
        for (int i = 0; i < n; ++i) {
            for (int j = 1; j <= m; ++j) {
                int nj = j + (j & -j);
                if (nj <= m) {
                    tree[i * m + nj - 1] = op(tree[i * m + nj - 1], tree[i * m + j - 1]);
                }
            }
        }
        for (int i = 1; i <= n; ++i) {
            int ni = i + (i & -i);
            if (ni <= n) {
                for (int j = 0; j < m; ++j) {
                    tree[(ni - 1) * m + j] = op(tree[(ni - 1) * m + j], tree[(i - 1) * m + j]);
                }
            }
        }
    }
};

} // namespace ds
} // namespace cp
#endif