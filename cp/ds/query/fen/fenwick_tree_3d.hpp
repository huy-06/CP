#include <vector>
#include <cassert>
#include <concepts>
#include "../../../traits/group.hpp"

#ifndef CP_DS_QUERY_FEN_FENWICK_TREE_3D
#define CP_DS_QUERY_FEN_FENWICK_TREE_3D
namespace cp {
namespace ds {

/**
 * @brief Cấu trúc dữ liệu Fenwick Tree 3 Chiều tổng quát theo Monoid / Group.
 *
 * - Hỗ trợ `add` và `prefix_query` với mọi **Monoid giao hoán**.
 * - Hỗ trợ `box_query`, `point_query`, `set` khi có nghịch đảo `inv` (**Group**).
 *
 * @tparam Info Kiểu phần tử `Tp` (tự hiểu là `add_group<Tp>`), struct monoid/group, hoặc `info` kèm hàm rời.
 * @tparam fop  (Tùy chọn) Hàm kết hợp `op(a, b)`.
 * @tparam fe   (Tùy chọn) Hàm trả về phần tử đơn vị `e()`.
 * @tparam finv (Tùy chọn) Hàm trả về phần tử nghịch đảo `inv(a)`.
 *
 * **Ví dụ:**
 * ```cpp
 * cp::ds::fenwick_tree_3d<long long> bit_sum(n, m, p);
 * cp::ds::fenwick_tree_3d<cp::ds::monoid::bit_xor<int>> bit_xor(n, m, p); // tự include monoid.hpp
 * ```
 */
template <
    typename Info,
    auto fop = nullptr,
    auto fe = nullptr,
    auto finv = nullptr
>
class fenwick_tree_3d {
public:
    using monoid_type = cp::traits::resolve_group_t<Info, fop, fe, finv>;
    using value_type = typename monoid_type::value_type;

    static_assert(cp::traits::commutative_monoid<monoid_type>,
                  "fenwick_tree_3d requires a commutative monoid.");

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
    fenwick_tree_3d() : n(0), m(0), p(0) {}

    /// @brief Khởi tạo cây kích thước n x m x p, giá trị mặc định val (mặc định e())
    fenwick_tree_3d(int n, int m, int p, const value_type& val = e()) {
        init(n, m, p, val);
    }

    /// @brief Khởi tạo cây từ mảng 3D có sẵn
    template <typename T>
    explicit fenwick_tree_3d(const std::vector<std::vector<std::vector<T>>>& data) {
        init(data);
    }

    /// @brief Cấp phát lại cây kích thước n x m x p với giá trị mặc định val trong O(N * M * P)
    void init(int n, int m, int p, const value_type& val = e()) {
        this->n = n;
        this->m = m;
        this->p = p;
        if constexpr (std::equality_comparable<value_type>) {
            if (val == e()) {
                tree.assign(n * m * p, e());
                return;
            }
        }
        tree.assign(n * m * p, val);
        build_tree();
    }

    /// @brief Xây dựng lại cây từ mảng 3D có sẵn trong O(N * M * P)
    template <typename T>
    void init(const std::vector<std::vector<std::vector<T>>>& data) {
        n = static_cast<int>(data.size());
        if (n == 0) {
            m = 0;
            p = 0;
            tree.clear();
            return;
        }

        m = static_cast<int>(data[0].size());
        if (m == 0) {
            p = 0;
            tree.clear();
            return;
        }

        p = static_cast<int>(data[0][0].size());
        tree.assign(n * m * p, e());
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                for (int k = 0; k < p; ++k) {
                    tree[i * m * p + j * p + k] = static_cast<value_type>(data[i][j][k]);
                }
            }
        }
        build_tree();
    }

    /// @brief Kết hợp thêm `val` vào ô (x, y, z)
    void add(int x, int y, int z, const value_type& val) {
        assert(0 <= x && x < n);
        assert(0 <= y && y < m);
        assert(0 <= z && z < p);

        for (int i = x + 1; i <= n; i += i & -i) {
            for (int j = y + 1; j <= m; j += j & -j) {
                for (int k = z + 1; k <= p; k += k & -k) {
                    int idx = (i - 1) * m * p + (j - 1) * p + (k - 1);
                    tree[idx] = op(tree[idx], val);
                }
            }
        }
    }

    /// @brief Gán giá trị `val` tại ô (x, y, z) (yêu cầu Group có `inv`)
    void set(int x, int y, int z, const value_type& val)
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= x && x < n);
        assert(0 <= y && y < m);
        assert(0 <= z && z < p);

        value_type cur = point_query(x, y, z);
        add(x, y, z, op(val, inv(cur)));
    }

    /// @brief Truy vấn tiền tố khối hộp [0, x) x [0, y) x [0, z)
    value_type prefix_query(int x, int y, int z) const {
        assert(0 <= x && x <= n);
        assert(0 <= y && y <= m);
        assert(0 <= z && z <= p);

        value_type ans = e();
        for (int i = x; i > 0; i -= i & -i) {
            for (int j = y; j > 0; j -= j & -j) {
                for (int k = z; k > 0; k -= k & -k) {
                    ans = op(ans, tree[(i - 1) * m * p + (j - 1) * p + (k - 1)]);
                }
            }
        }
        return ans;
    }

    /// @brief Lấy giá trị tại ô (x, y, z) (yêu cầu Group có `inv`)
    value_type point_query(int x, int y, int z) const
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= x && x < n);
        assert(0 <= y && y < m);
        assert(0 <= z && z < p);

        return box_query(x, y, z, x + 1, y + 1, z + 1);
    }

    /// @brief Truy vấn khối hộp [xs, xe) x [ys, ye) x [zs, ze) (yêu cầu Group có `inv`)
    value_type box_query(int xs, int ys, int zs, int xe, int ye, int ze) const
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= xs && xs <= xe && xe <= n);
        assert(0 <= ys && ys <= ye && ye <= m);
        assert(0 <= zs && zs <= ze && ze <= p);
        if (xs == xe || ys == ye || zs == ze) return e();

        value_type pos = op(op(prefix_query(xe, ye, ze), prefix_query(xs, ys, ze)),
                            op(prefix_query(xs, ye, zs), prefix_query(xe, ys, zs)));
        value_type neg = op(op(prefix_query(xs, ye, ze), prefix_query(xe, ys, ze)),
                            op(prefix_query(xe, ye, zs), prefix_query(xs, ys, zs)));
        return op(pos, inv(neg));
    }

    /// @brief Truy vấn trên toàn bộ khối [0, n) x [0, m) x [0, p)
    value_type all_query() const {
        return prefix_query(n, m, p);
    }

private:
    int n, m, p;
    std::vector<value_type> tree;

    void build_tree() {
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                for (int k = 1; k <= p; ++k) {
                    int nk = k + (k & -k);
                    if (nk <= p) {
                        int base = i * m * p + j * p;
                        tree[base + nk - 1] = op(tree[base + nk - 1], tree[base + k - 1]);
                    }
                }
            }
        }
        for (int i = 0; i < n; ++i) {
            for (int j = 1; j <= m; ++j) {
                int nj = j + (j & -j);
                if (nj <= m) {
                    int base = i * m * p;
                    for (int k = 0; k < p; ++k) {
                        tree[base + (nj - 1) * p + k] = op(tree[base + (nj - 1) * p + k], tree[base + (j - 1) * p + k]);
                    }
                }
            }
        }
        for (int i = 1; i <= n; ++i) {
            int ni = i + (i & -i);
            if (ni <= n) {
                int mp = m * p;
                for (int jk = 0; jk < mp; ++jk) {
                    tree[(ni - 1) * mp + jk] = op(tree[(ni - 1) * mp + jk], tree[(i - 1) * mp + jk]);
                }
            }
        }
    }
};

} // namespace ds
} // namespace cp
#endif