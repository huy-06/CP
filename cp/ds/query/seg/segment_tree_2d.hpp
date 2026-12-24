#include <vector>
#include <cassert>
#include "../../../traits/monoid.hpp"

#ifndef CP_DS_QUERY_SEG_SEGMENT_TREE_2D
#define CP_DS_QUERY_SEG_SEGMENT_TREE_2D
namespace cp {
namespace ds {

/**
 * @brief Cấu trúc dữ liệu Segment Tree 2 Chiều (hỗ trợ cả Monoid struct lẫn truyền hàm rời).
 *
 * @tparam Info Kiểu Monoid (vd: `cp::ds::monoid::add<long long>`) HOẶC kiểu phần tử `info`.
 * @tparam fop  (Tùy chọn) Hàm kết hợp `op(a, b)` — nhận `info`, `const info&`, hoặc lambda không capture.
 * @tparam fe   (Tùy chọn) Hàm trả về phần tử đơn vị `e()`.
 *
 * **Ví dụ:**
 * ```cpp
 * cp::ds::segment_tree_2d<cp::ds::monoid::max<int>> seg2d_1(n, m);
 *
 * struct info { int mx; };
 * info op(const info& a, const info& b) { return {std::max(a.mx, b.mx)}; }
 * info e() { return {0}; }
 * cp::ds::segment_tree_2d<info, op, e> seg2d_2(n, m);
 * ```
 */
template <
    class Info,
    auto fop = nullptr,
    auto fe = nullptr
>
class segment_tree_2d {
public:
    using monoid_type = cp::traits::resolve_monoid_t<Info, fop, fe>;
    using value_type = typename monoid_type::value_type;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return monoid_type::op(a, b);
    }

    static constexpr value_type e() {
        return monoid_type::e();
    }


    segment_tree_2d() : n(0), m(0), size_n(0), size_m(0) {}

    explicit segment_tree_2d(int n, int m, const value_type& val = e()) {
        init(n, m, val);
    }

    explicit segment_tree_2d(const std::vector<std::vector<value_type>>& data) {
        init(data);
    }

    void init(int n, int m, const value_type& val = e()) {
        std::vector<std::vector<value_type>> data(n, std::vector<value_type>(m, val));
        init(data);
    }

    // O(n * m)
    void init(const std::vector<std::vector<value_type>>& data) {
        if (data.empty() || data[0].empty()) return;
        n = static_cast<int>(data.size());
        m = static_cast<int>(data[0].size());

        for (size_n = 1; size_n < n; size_n <<= 1);
        for (size_m = 1; size_m < m; size_m <<= 1);

        tree.assign(4 * size_n * size_m, e());

        for (int i = 0; i < n; ++i) {
            int row_idx = size_n + i;
            for (int j = 0; j < m; ++j) {
                tree[id(row_idx, size_m + j)] = data[i][j];
            }
            for (int j = size_m - 1; j > 0; --j) {
                pull_y(row_idx, j);
            }
        }

        for (int i = size_n - 1; i > 0; --i) {
            for (int j = 1; j < 2 * size_m; ++j) {
                pull_x(i, j);
            }
        }
    }

    // O(log(n) * log(m))
    void set(int x, int y, const value_type& val) {
        assert(0 <= x && x < n && 0 <= y && y < m);
        x += size_n;
        y += size_m;

        tree[id(x, y)] = val;
        for (int j = y >> 1; j > 0; j >>= 1) {
            pull_y(x, j);
        }

        for (int i = x >> 1; i > 0; i >>= 1) {
            pull_x(i, y);

            for (int j = y >> 1; j > 0; j >>= 1) {
                pull_y(i, j); 
            }
        }
    }

    // O(log(n) * log(m)) — kết hợp thêm val vào ô (x, y): a[x][y] = op(a[x][y], val)
    void add(int x, int y, const value_type& val) {
        assert(0 <= x && x < n && 0 <= y && y < m);
        x += size_n;
        y += size_m;

        tree[id(x, y)] = op(tree[id(x, y)], val);
        for (int j = y >> 1; j > 0; j >>= 1) {
            pull_y(x, j);
        }

        for (int i = x >> 1; i > 0; i >>= 1) {
            pull_x(i, y);

            for (int j = y >> 1; j > 0; j >>= 1) {
                pull_y(i, j); 
            }
        }
    }

    value_type point_query(int x, int y) const {
        assert(0 <= x && x < n && 0 <= y && y < m);
        return tree[id(x + size_n, y + size_m)];
    }

    // O(log(n) * log(m))
    value_type rect_query(int xs, int ys, int xe, int ye) const {
        assert(0 <= xs && xs <= xe && xe <= n);
        assert(0 <= ys && ys <= ye && ye <= m);

        value_type sml = e();
        value_type smr = e();
        int lx = xs + size_n;
        int rx = xe + size_n;

        while (lx < rx) {
            if (lx & 1) {
                sml = op(sml, query_y(lx++, ys, ye));
            }
            if (rx & 1) {
                smr = op(query_y(--rx, ys, ye), smr);
            }
            lx >>= 1;
            rx >>= 1;
        }
        return op(sml, smr);
    }

    value_type all_query() const {
        if (n == 0 || m == 0) return e();
        return tree[id(1, 1)];
    }

private:
    int n, m;
    int size_n, size_m;
    std::vector<value_type> tree;

    inline int id(int x, int y) const {
        return x * (2 * size_m) + y;
    }

    void pull_y(int x, int y) {
        tree[id(x, y)] = op(tree[id(x, y << 1)], tree[id(x, (y << 1) | 1)]);
    }

    void pull_x(int x, int y) {
        tree[id(x, y)] = op(tree[id(x << 1, y)], tree[id((x << 1) | 1, y)]);
    }

    value_type query_y(int row_idx, int ys, int ye) const {
        value_type sml = e();
        value_type smr = e();
        int ly = ys + size_m;
        int ry = ye + size_m;

        while (ly < ry) {
            if (ly & 1) sml = op(sml, tree[id(row_idx, ly++)]);
            if (ry & 1) smr = op(tree[id(row_idx, --ry)], smr);
            ly >>= 1;
            ry >>= 1;
        }
        return op(sml, smr);
    }
};

} // namespace ds
} // namespace cp
#endif