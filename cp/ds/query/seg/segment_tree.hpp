#include <vector>
#include <cassert>
#include "../../../traits/monoid.hpp"

#ifndef CP_DS_QUERY_SEG_SEGMENT_TREE
#define CP_DS_QUERY_SEG_SEGMENT_TREE
namespace cp {
namespace ds {

/**
 * @brief Cấu trúc dữ liệu Segment Tree (hỗ trợ cả Monoid struct lẫn truyền hàm rời).
 *
 * @tparam Info Kiểu Monoid (vd: `cp::ds::monoid::add<long long>`) HOẶC kiểu phần tử `info`.
 * @tparam fop  (Tùy chọn) Hàm kết hợp `op(a, b)` — chấp nhận `(info, info)`,
 *              `(const info&, const info&)` hoặc lambda không capture (C++20).
 * @tparam fe   (Tùy chọn) Hàm trả về phần tử đơn vị `e()`.
 *
 * **Cách 1 — Dùng preset Monoid:**
 * ```cpp
 * cp::ds::segment_tree<cp::ds::monoid::add<long long>> seg_sum(n);
 * cp::ds::segment_tree<cp::ds::monoid::max<long long>> seg_max(n);
 * ```
 *
 * **Cách 2 — Tự định nghĩa `info`, `op`, `e` (dùng `const info&` để tránh copy):**
 * ```cpp
 * struct info { long long sum; };
 * info op(const info& a, const info& b) { return {a.sum + b.sum}; }
 * info e() { return {0}; }
 * cp::ds::segment_tree<info, op, e> seg(n);
 * ```
 */
template <
    class Info,
    auto fop = nullptr,
    auto fe = nullptr
>
class segment_tree {
public:
    using monoid_type = cp::traits::resolve_monoid_t<Info, fop, fe>;
    using value_type = typename monoid_type::value_type;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return monoid_type::op(a, b);
    }

    static constexpr value_type e() {
        return monoid_type::e();
    }

    /// @brief Khởi tạo cây rỗng
    segment_tree() : n(0), size(0) {}

    /// @brief Khởi tạo cây với n phần tử, giá trị mặc định là val (nếu không truyền sẽ dùng e())
    explicit segment_tree(int n, const value_type& val = e()) {
        init(n, val);
    }

    /// @brief Khởi tạo cây từ một mảng có sẵn (vector)
    explicit segment_tree(const std::vector<value_type>& data) {
        init(data);
    }

    /// @brief Cấp phát lại cây với n phần tử, giá trị mặc định là val
    void init(int n, const value_type& val = e()) {
        this->n = n;
        for (size = 1; size < this->n; size <<= 1);
        tree.assign(2 * size, e());
        for (int i = 0; i < this->n; ++i) tree[size + i] = val;
        for (int i = size - 1; i > 0; --i) pull(i);
    }

    /// @brief Xây dựng lại cây từ một mảng có sẵn
    void init(const std::vector<value_type>& data) {
        n = static_cast<int>(data.size());
        for (size = 1; size < n; size <<= 1);
        tree.assign(2 * size, e());
        for (int i = 0; i < n; ++i) tree[size + i] = data[i];
        for (int i = size - 1; i > 0; --i) pull(i);
    }

    /// @brief Gán giá trị val cho phần tử tại vị trí p (0-indexed)
    void set(int p, const value_type& val) {
        assert(0 <= p && p < n);
        p += size;
        tree[p] = val;
        for (p >>= 1; p > 0; p >>= 1) pull(p);
    }

    /// @brief Kết hợp thêm giá trị `val` vào vị trí `p` (`a[p] = op(a[p], val)`, 0-indexed)
    void add(int p, const value_type& val) {
        assert(0 <= p && p < n);
        p += size;
        tree[p] = op(tree[p], val);
        for (p >>= 1; p > 0; p >>= 1) pull(p);
    }

    /// @brief Lấy giá trị tại vị trí p (0-indexed)
    value_type point_query(int p) const {
        assert(0 <= p && p < n);
        return tree[p + size];
    }

    /// @brief Truy vấn trong nửa khoảng[l, r) (0-indexed)
    value_type range_query(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        value_type sml = e();
        value_type smr = e();
        l += size;
        r += size;
        while (l < r) {
            if (l & 1) sml = op(sml, tree[l++]);
            if (r & 1) smr = op(tree[--r], smr);
            l >>= 1;
            r >>= 1;
        }
        return op(sml, smr);
    }

    /// @brief Truy vấn trên toàn bộ mảng [0, n)
    value_type all_query() const {
        if (n == 0) return e();
        return tree[1];
    }

    /// @brief Tìm kiếm nhị phân trên Segment Tree (Trái sang Phải).
    /// Tìm r lớn nhất thỏa mãn hàm pred(op(a[l..r-1])) trả về true.
    /// Pred(x)
    template <typename F>
    int max_right(int l, F&& pred) const {
        assert(0 <= l && l <= n);
        assert(pred(e()));
        if (l == n) return n;
        value_type sm = e();
        l += size;
        do {
            while ((l & 1) == 0) l >>= 1;
            if (!pred(op(sm, tree[l]))) {
                while (l < size) {
                    l <<= 1;
                    if (pred(op(sm, tree[l]))) {
                        sm = op(sm, tree[l]);
                        l++;
                    }
                }
                return l - size;
            }
            sm = op(sm, tree[l]);
            l++;
        } while ((l & -l) != l);
        return n;
    }

    /// @brief Tìm kiếm nhị phân trên Segment Tree (Phải sang Trái).
    /// Tìm l nhỏ nhất thỏa mãn hàm pred(op(a[l..r-1])) trả về true.
    /// Pred(x)
    template <typename F>
    int min_left(int r, F&& pred) const {
        assert(0 <= r && r <= n);
        assert(pred(e()));
        if (r == 0) return 0;
        value_type sm = e();
        r += size;
        do {
            r--;
            while (r > 1 && (r & 1)) r >>= 1;
            if (!pred(op(tree[r], sm))) {
                while (r < size) {
                    r = (r << 1) | 1;
                    if (pred(op(tree[r], sm))) {
                        sm = op(tree[r], sm);
                        r--;
                    }
                }
                return r + 1 - size;
            }
            sm = op(tree[r], sm);
        } while ((r & -r) != r);
        return 0;
    }

private:
    int n, size;
    std::vector<value_type> tree;

    /// @brief Cập nhật nút i từ 2 nút con
    void pull(int i) {
        tree[i] = op(tree[i << 1], tree[(i << 1) | 1]);
    }
};

} // namespace ds
} // namespace cp
#endif